#define PROG_LIBSTORAGE
#include <libdataSender/DatasenderOptions.h>              // boost options
#include <libdataSender/DBWorker_RB.h>
#include <dbpg/DBPGException.h>
#include <dbpg/aux_dbpg.h>

#include <libcommon/ServerSettings.h>
#include <dbpg/tmk_fabricWriterDB.h>
#include <dbpg/tmk_fabricWriterWinnum.h>

#include <libinfrastructure/channel_manager/SourcesHolder.h>
#include <libdataSender/IRemoteDatasender.h>
#include <storage/sqlite_interop/load_configFile.h>
#include <storage/sqlite_interop/create_configFile.h>

#include <libcommon/config_factory.h>
#include <libcommon/configurator.h>
#include <libcommon/config_exceptions.h>
#include <libcommon/ServerSettings.h>
#include <libcommon/DBconnection_Config.h>
#include <libcommon/WinnumConnection_Config.h>
#include <libcommon/SQLiteConnection_Config.h>

#include <libcommon/libstorage_types.h>
#include <libremoting/SoA.h>

#include <opencv2/core.hpp>
#include <opencv2/highgui.hpp>

#include <boost/lexical_cast.hpp>                                    // to convert from string to int
#include <libpq-fe.h>                                                // for conection to Postgresql by libpq      (c  )

#include <memory>
#include <thread>
#include <mutex>
#include <atomic>
#include <condition_variable>   // for conditional_variable
#include <chrono>
#include <limits>
#include <cstdio>               // fprintf
#include <utility>              // for using std::pair
#include <sstream>              // for using ss stringstream
#include <list>

// --- for rpc  --- 
#include <libinfrastructure/channel_manager/OutputRBHolder.h>
#include <libinfrastructure/state_tracking/StateTracker.h>
#include <pevents/pevent_wrapper.h>

using namespace std::literals::chrono_literals;
using tmk::common::configuration::Configuration;
using tmk::common::configuration::ChannelSettings;
using tmk::common::configuration::ServerSettings;
using tmk::common::configuration::DBconnection_Config;
using tmk::common::configuration::WinnumConnection_Config;
using tmk::program_options::DatasenderOptions;
using tmk::infrastructure::channel_manager::RBHolder;
using tmk::dbpg::data_InitStateDB;

using namespace tmk::infrastructure;
using namespace tmk::infrastructure::channel_manager;
using tmk::program_options::MODE_MIDDLE_BLOCKDB;
namespace tmk_config = tmk::common::configuration;
namespace tc  = tmk::configData;
namespace tp  = tmk::program_options;
namespace rem = tmk::remoting;

void showCurrentMode(tmk::program_options::MODE_MIDDLE_BLOCKDB mode);



int main(int argc, char* argv[])
{
    INITLOGGER
    tmk::PEvent interruptedEvent(true, false);

    size_t maxNumObjects_inQueue = 100;                                               // settings - number objects in queue 

    DatasenderOptions dataSenderOptions;
    auto loadedServerSettings   = ServerSettings();
    auto loadedServerDBSettings = DBconnection_Config();
    ChannelSettings                                       loadedChannelSettings;      // for getting pair names: RingBufferName <-> SegmentName
    WinnumConnection_Config                               loadedwinnumConfig;
    // --- variables for init connection to DB ---
    [[maybe_unused]] tmk::storage::ObservableType         obj_type;                   // type 'ObservableType::PIPE', 'ObservableType::MANDREL', 'ObservableType::BILLET'
    [[maybe_unused]] std::string                          str_obj_type;               // type 'PIPE', 'MANDREL', 'BILLET'
    [[maybe_unused]] std::string                          connectionDB_string;
           
    // [[maybe_unused]] std::string                       selected_date = "'2022-10-07'";
    [[maybe_unused]] std::string                          selected_date = tmk::dbpg::AUX_DBPG::getDate_Today();
    // --- get this data from DB Postgresql       
    [[maybe_unused]] size_t                               number_objects_on_date          = 0;   // how many objects was on selected date, example on date "2022-10-28" was 1425 object - pipes       
    [[maybe_unused]] size_t                               max_id_for_selected_object_type = 0;   // max id of object, for example last id for mandrel in db is 158 with taking into account type_obj, 
    [[maybe_unused]] size_t                               max_id_global                   = 0;   // max id of DB with out taking into account type_ob

    std::unique_ptr<tmk::dbpg::fabricWriterDB >           fabricDB;
    std::unique_ptr<tmk::dbpg::fabricWriterWinnum >       fabricWinnum;
    std::unique_ptr<tmk::dbpg::Writer>                    pWriter(nullptr);

    std::unique_ptr<tmk::dbpg::Connection_toDB>           connectionDB;
    std::unique_ptr<tmk::dbpg::DBWorker_RB>               dbworker_rb;
    
    std::unique_ptr<tmk::remoting::SoA>                   client_pSoa;
    std::unique_ptr<tmk::remoting::IRemoteChannelManager> pChManager;
    std::unique_ptr<SourcesHolder>                        src_holder;

    std::list<std::string>                                list_nameRB;
    {
        state::StateTracker tracker;
        tracker.Configure()
        .AddStage<state::ApplicationStates::Initialized>([&, argc, argv]() 
        {
            LOGSCOPE("[datasender_toWinnum_Postgresql]: initialization phase");
            auto Options = tp::parsing_programm_options(argc, argv);
            COMMON_ASSERT(!Options, false, "[datasender_toWinnum_Postgresql]: Some options not specified");
            dataSenderOptions = *Options;
            tmk_config::Configuration::Reset();
            tmk_config::Configuration::Load(dataSenderOptions.getConfigFile());
            loadedServerSettings   = static_cast<const ServerSettings&>(Configuration::Instance().getByTag(ServerSettings::configType));
            loadedServerDBSettings = static_cast<const DBconnection_Config&>(Configuration::Instance().getByTag(DBconnection_Config::configType));
            loadedChannelSettings  = static_cast<const ChannelSettings&>(Configuration::Instance().getByTag(ChannelSettings::configType));
            loadedwinnumConfig     = static_cast<const WinnumConnection_Config&>(Configuration::Instance().getByTag(WinnumConnection_Config::configType));                                

            connectionDB_string = loadedServerDBSettings.get_connectionString();
            obj_type            = loadedServerDBSettings.get_type_Object_inObservableType();
            str_obj_type        = loadedServerDBSettings.get_type_Object();

            connectionDB.reset(new tmk::dbpg::Connection_toDB(loadedServerDBSettings));

            showCurrentMode(dataSenderOptions.mode);
            switch (dataSenderOptions.mode)
            {
                case tp::MODE_MIDDLE_BLOCKDB::MODE_DB_RB :
                        {
                            TRACE_N_CONSOLE(INFO, "[datasender_toWinnum_Postgresql]: Hello i'm here !!!");
                            TRACE_N_CONSOLE(INFO, "[datasender_toWinnum_Postgresql]: object : %s", loadedServerDBSettings.get_type_Object());
                            
                            fabricDB.reset(new tmk::dbpg::fabricWriterDB( *(connectionDB.get()), loadedServerDBSettings ));
                            pWriter.reset(fabricDB->create() );
                            // --- check what pWriter good pointer, not nullptr
                            if (pWriter == nullptr)
                            {
                                TRACE_N_CONSOLE(ERROR, "fabric fabricDB generate  pWriter == nullptr");
                                throw(DBPGException("fabricDB generate  pWriter == nullptr, can't construct WriterDB"));
                            }
                            break;
                        }
                case tp::MODE_MIDDLE_BLOCKDB::MODE_WINNUM_RB :
                        {
                            fabricWinnum.reset(new tmk::dbpg::fabricWriterWinnum(loadedwinnumConfig, loadedServerDBSettings.get_type_Object_inObservableType() ));
                            pWriter.reset(fabricWinnum->create() );
                            // --- check what pWriter good pointer, not nullptr
                            if (pWriter == nullptr)
                            {
                                TRACE_N_CONSOLE(ERROR, "fabric fabricWinnum generate  pWriter == nullptr");
                                throw(DBPGException("fabricWinnum generate  pWriter == nullptr, can't construct WriterWinnum"));
                            }
                            break;
                        }
                default:{ 
                          break;
                        }
            }
        })
        // --- start application ---
        .AddStage<state::ApplicationStates::Started>([&]() 
        {
            TRACE_N_CONSOLE(INFO, "[datasender_toWinnum_Postgresql]: Starting....");

            //---------------
        //        // --- work --- get id from DB ---
        //        if (MODE_MIDDLE_BLOCKDB::MODE_WINNUM_RB == dataSenderOptions.mode)
        //        {
        //        
        //            // --- construct server ---
        //            rem::SoAArgs server_args={ .url         = "127.0.0.1",
        //                                       .port        = 60001,
        //                                       .concurrency = 1
        //                                     };
        //            
        //            rem::LocalSoA serverSOA(server_args);
        //            std::unique_ptr<tmk::remoting::SoA> pSoa;
        //        
        //            // --- construct client ---
        //            rem::SoA client=rem::SoA::ConnectToServer(server_args);
        //            rem::IRemoteDatasender* pIface = client.CreateInterface<rem::IRemoteDatasender>();
        //            (void)pIface;
        //        
        //            bool result_operation = false;
        //            pIface->get_dataDB(  obj_type,
        //                                 connectionDB_string,
        //                                 selected_date,
        //                                 number_objects_on_date,
        //                                 max_id_for_selected_object_type,
        //                                 max_id_global
        //                               );
        //            if (!result_operation)
        //            {
        //                TRACE_N_CONSOLE(INFO, "[datasender_toWinnum_Postgresql]: can't read DB, error  %d", result_operation); 
        //            }
        //            else
        //            {
        //                TRACE_N_CONSOLE(INFO, "[datasender_toWinnum_Postgresql]: read DB, on date            : %s,  number_objects_on_date          :  %zu", selected_date, number_objects_on_date); 
        //                TRACE_N_CONSOLE(INFO, "[datasender_toWinnum_Postgresql]: read DB, for object type    : %s,  max_id_for_selected_object_type :  %zu", str_obj_type,  max_id_for_selected_object_type); 
        //                TRACE_N_CONSOLE(INFO, "[datasender_toWinnum_Postgresql]: read DB, without object type: - ,  max_id_global                   :  %zu", max_id_global); 
        //            }
        //        
        //        }
        //        //---------------

            TRACE(INFO, "[datasender_toWinnum_Postgresql]: Getting run mode...");
            auto runMode = dataSenderOptions.getBlockRunningMode();
            switch (runMode)
            {
                case tmk::common::BlockRunningMode::Infrastructure: 
                {
                    TRACE(INFO, "[datasender_toWinnum_Postgresql]: Constructing soa");
                    tmk::remoting::SoAArgs soa_args = 
                    {
                        .url  = loadedServerSettings.getMainSoaAddress(),
                        .port = loadedServerSettings.getMainSoaPort(),
                        .concurrency = loadedServerSettings.getMainSoaConcurrency()
                    };
                    client_pSoa = std::make_unique<tmk::remoting::SoA>(std::move(tmk::remoting::SoA::ConnectToServer(soa_args)));
                    TRACE(INFO, "[datasender_toWinnum_Postgresql]: Connected to soa...");
                 


                    auto *pIface = client_pSoa->CreateInterface<tmk::remoting::IRemoteChannelManager>();
                    pChManager.reset(pIface);
                    TRACE(INFO, "[datasender_toWinnum_Postgresql]: Interface connected..");
                    src_holder.reset(new SourcesHolder(loadedChannelSettings,pIface));
                    TRACE(INFO, "[datasender_toWinnum_Postgresql]: Constructing RBHolder...");

                    

                //    // --- get init data ---
                //    if (MODE_MIDDLE_BLOCKDB::MODE_WINNUM_RB == dataSenderOptions.mode)
                //    {
                //        
                //        TRACE(INFO, "[Im HERE 01]:  inside block MODE_WINNUM_RB == dataSenderOptions.mode ");
                //        // --- construct client ---
                //        //rem::SoA client=rem::SoA::ConnectToServer(server_args);
                //        // --- construct client ---
                //        
                //        //    rem::SoA client=rem::SoA::ConnectToServer(soa_ep);  
                //        //    rem::IRemoteDatasender* pIface_datasender = client.CreateInterface<rem::IRemoteDatasender>();
                //        
                //        rem::IRemoteDatasender* pIface_datasender = pSoa->CreateInterface<rem::IRemoteDatasender>();
                //        (void)pIface_datasender;
                //                            
                //        bool result_operation = false;
                //        
                //        dbworker_rb->get_init_dataDB(selected_date,
                //                                     number_objects_on_date,
                //                                     max_id_for_selected_object_type,
                //                                     max_id_global);
                //        
                //        data_InitStateDB dataDB;
                //        dataDB.max_id_for_selected_object_type = max_id_for_selected_object_type;
                //        dataDB.number_objects_on_date          = number_objects_on_date;
                //        dataDB.max_id_global                   = max_id_global;
                //        
                //        dbworker_rb->set_init_struct(dataDB);
                //        if (!result_operation)
                //        {
                //            TRACE_N_CONSOLE(INFO, "[datasender_toWinnum_Postgresql]: can't read DB, error  %d", result_operation); 
                //        }
                //        else
                //        {
                //            TRACE_N_CONSOLE(INFO, "[datasender_toWinnum_Postgresql]: read DB, on date            : %s,  number_objects_on_date          :  %zu", selected_date, number_objects_on_date); 
                //            TRACE_N_CONSOLE(INFO, "[datasender_toWinnum_Postgresql]: read DB, for object type    : %s,  max_id_for_selected_object_type :  %zu", str_obj_type,  max_id_for_selected_object_type); 
                //            TRACE_N_CONSOLE(INFO, "[datasender_toWinnum_Postgresql]: read DB, without object type: - ,  max_id_global                   :  %zu", max_id_global); 
                //        }
                //    } // end if (MODE_MIDDLE_BLOCKDB::MODE_WINNUM_RB == dataSenderOptions.mode)
                        
                                           
                        
                    //    dbworker_rb->get_init_dataDB(selected_date,
                    //                                 number_objects_on_date,
                    //                                 max_id_for_selected_object_type,
                    //                                 max_id_global);

                    break;
                }
                case tmk::common::BlockRunningMode::Standalone:
                {
                    src_holder.reset(new SourcesHolder(loadedChannelSettings));
                   // src_holder->OpenSources({dataSenderOptions.nameRB});
                    break;
                }
            }  // end switch

            showCurrentMode(dataSenderOptions.mode); 
            // --- main programm section ---
            // src_holder->OpenSources({dataSenderOptions.nameRB});


            src_holder->OpenSources({dataSenderOptions.nameRB});


            // --- async variant ---
            std::future<void> fut;
            fut = std::async([&]()
            {

            try {

                    {


                        
                        dbworker_rb.reset(new tmk::dbpg::DBWorker_RB(dataSenderOptions.mode,
                                                                     loadedServerDBSettings,
                                                                     (*src_holder)[dataSenderOptions.nameRB],
                                                                     maxNumObjects_inQueue, pWriter.get()));
                        
                        //=========================================================
                             // --- !!! test data, delete after using !!! [1]---
                             data_InitStateDB dataDB;
                             dataDB.max_id_for_selected_object_type = 1501;
                             dataDB.number_objects_on_date          = 0;
                             dataDB.max_id_global                   = 1501;
                             dbworker_rb->set_init_struct(dataDB);
                             // --- !!! test data, delete after using !!! [2]---
                        //=========================================================
                        // std::chrono::milliseconds value_time = 500ms;
                        std::chrono::milliseconds value_time = 500ms;
                        while(neosmart::WaitForEvent(interruptedEvent,10)==WAIT_TIMEOUT)
                        {
                            dbworker_rb->WorkWithObjectNonStatic(value_time.count());
                        }
                    }
                } // end try --- end main programm section---
                catch(const std::exception& ex)
                {
                            TRACE_N_CONSOLE(ERROR,"[datasender_toWinnum_Postgresql]: exception was caught:\"%s\"",ex.what());
                            neosmart::SetEvent(interruptedEvent);
                }
                catch (...)
                {
                            TRACE_N_CONSOLE(ERROR,"[datasender_toWinnum_Postgresql]: unknow exeception was caught");
                            neosmart::SetEvent(interruptedEvent);
                }
            });   // end fut = std::async([&])
            neosmart::WaitForEvent(interruptedEvent);
            try
            {
                fut.get();
            }
            catch(const std::exception& ex)
            {
                TRACE_N_CONSOLE(ERROR,"[datasender_toWinnum_Postgresql]: Error launching server :\n%s",ex.what());
            }
            catch(...)
            {
                TRACE_N_CONSOLE(ERROR,"[datasender_toWinnum_Postgresql]: Unknown error launching server");
            }
            src_holder.reset();
            pChManager.reset();
            client_pSoa.reset();
            //  client.reset();

            TRACE_N_CONSOLE(ERROR, "[datasender_toWinnum_Postgresql] : shutdowned...");
        })
        .AddStage<state::ApplicationStates::Interrupted>( [&]() { neosmart::SetEvent(interruptedEvent); })
        .AddStage<state::ApplicationStates::Stopped>(     [&]() { neosmart::SetEvent(interruptedEvent); })
        .Commit()
        .Start();

    } // end lable --- start ---

    return 0;
}

void showCurrentMode(tmk::program_options::MODE_MIDDLE_BLOCKDB mode)
{
    //    if (mode == tp::MODE_MIDDLE_BLOCKDB::MODE_DB)
    //    {
    //        TRACE_N_CONSOLE(INFO, "[datasender_toWinnum_Postgresql]: We will work with DB get object from pipelene");    
    //    }
    //    if (mode == tp::MODE_MIDDLE_BLOCKDB::MODE_WINNUM)    
    //    {
    //        TRACE_N_CONSOLE(INFO, "[datasender_toWinnum_Postgresql]: We will work with WINNUM get object from pipelene");
    //    }
    if (mode == tp::MODE_MIDDLE_BLOCKDB::MODE_DB_RB)
    {
        TRACE_N_CONSOLE(INFO, "[datasender_toWinnum_Postgresql]: We will work with DB Postgresql get object from ringbuffer");
    }
    if (mode == tp::MODE_MIDDLE_BLOCKDB::MODE_WINNUM_RB)
    {
        TRACE_N_CONSOLE(INFO, "[datasender_toWinnum_Postgresql]: We will work with WINNUM get object from ringbuffer"); 
    }
}
