#define PROG_LIBSTORAGE
#include <libdataSender/DatasenderOptions.h>              // boost options
#include <libdataSender/DBWorker_RB.h>
#include <libdataSender/Holder_DBWorker.h>
#include <dbpg/DBPGException.h>
#include <dbpg/aux_dbpg.h>

#include <libcommon/ServerSettings.h>
#include <dbpg/tmk_fabricWriterDB.h>
#include <dbpg/tmk_fabricWriterWinnum.h>

#include <libinfrastructure/channel_manager/SourcesHolder.h>
#include <libdataSender/IRemoteDatasender.h>
#include <storage/sqlite_interop/load_configFile.h>
#include <storage/sqlite_interop/create_configFile.h>

#include <libcommon/ResourceMonitorConfig.h>
#include <libcommon/ResourceRegisterSettings.h>
#include <libinfrastructure/register/ResourceRegister.h>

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
#include <tuple>
#include <future>
#include <optional>

// --- for rpc  --- 
#include <libinfrastructure/channel_manager/OutputRBHolder.h>
#include <libinfrastructure/state_tracking/StateTracker.h>
#include <pevents/pevent_wrapper.h>

#include <unistd.h>

using namespace std::literals::chrono_literals;
using tmk::common::configuration::Configuration;
using tmk::common::configuration::ChannelSettings;
using tmk::common::configuration::ServerSettings;
using tmk::common::configuration::DBconnection_Config;
using tmk::common::configuration::WinnumConnection_Config;
using tmk::program_options::DatasenderOptions;
using tmk::infrastructure::channel_manager::RBHolder;
using tmk::dbpg::data_InitStateDB;
using tmk::dbpg::Holder_DBWorker;

using namespace tmk::infrastructure;
using namespace tmk::infrastructure::channel_manager;
using tmk::program_options::MODE_MIDDLE_BLOCKDB;
namespace tmk_config = tmk::common::configuration;
namespace tc  = tmk::configData;
namespace tp  = tmk::program_options;
namespace rem = tmk::remoting;

void showCurrentMode(tmk::program_options::MODE_MIDDLE_BLOCKDB mode);
using RetBundle = std::tuple<
                               int,                                                    //    port_serverPostgresqlDB,
                               tmk::common::configuration::DBconnection_Config&,       //    loadedServerDBSettings,
                               //  std::unique_ptr<tmk::remoting::SoA>&,               //    client_pSoa_datasender,
                               //  std::unique_ptr<tmk::remoting::IRemoteDatasender>&, //    pProvider_ofStartsIndexesDB,
                               bool&,                                                  //    result_operation
                               std::string&,                                           //    selected_date,
                               size_t&,                                                //    number_objects_on_date,
                               size_t&,                                                //    max_id_for_selected_object_type,
                               size_t&,                                                //    max_id_global
                               size_t&,                                                //    number_errors_objects_on_date,
                               size_t&                                                 //    max_id_from table errors_collection
                            >;

void func_try_to_connect_toDB (std::optional<RetBundle>& retBundle);


// --- add node in section "resource_register_settings" or use nameResource = rpc_ports_pool or other value or you dont connect datasender DB with datasender Winnum
//    {
//                   "begin_value": 34502,
//                   "end_value": 34510,
//                   "name": "rpc_ports_serverDBPostgresql_pool3",
//                   "reuse": true,
//                   "strategy": "INC"
//    }



int main(int argc, char* argv[])
{
    INITLOGGER
    
    tmk::PEvent interruptedEvent(true, false);

    [[maybe_unused]] size_t maxNumObjects_inQueue = 100;                              // settings - number objects in queue 

    DatasenderOptions dataSenderOptions;
    auto loadedServerSettings   = ServerSettings();
    auto loadedServerDBSettings = DBconnection_Config();
    ChannelSettings               loadedChannelSettings;      // for getting pair names: RingBufferName <-> SegmentName
    WinnumConnection_Config       loadedwinnumConfig;
    
    tmk::storage::ObservableType  obj_type;                   // type 'ObservableType::PIPE', 'ObservableType::MANDREL', 'ObservableType::BILLET'
    std::string                   str_obj_type;               // type 'PIPE', 'MANDREL', 'BILLET'
    std::string                   selected_date = tmk::dbpg::AUX_DBPG::getDate_Today();
    size_t                        number_objects_on_date              = 0;      // how many objects was on selected date, example on date "2022-10-28" was 1425 object - pipes       
    size_t                        max_id_for_selected_object_type     = 0;      // max id of object, for example last id for mandrel in db is 158 with taking into account type_obj, 
    size_t                        max_id_global                       = 0;      // max id of DB with out taking into account type_ob
    size_t                        number_errors_objects_on_date       = 0;      //    number_errors_objects_on_date,
    size_t                        max_id_from_table_errors_collection = 0;      // max_id_from table errors_collection

    // int                        port_serverPostgresqlDB             = 0;      // port for communication with serverPostgresqlDB IRemoteDatasender
    std::optional<int>            port_serverPostgresqlDB             = 0;      // port for communication with serverPostgresqlDB IRemoteDatasender

    std::unique_ptr<tmk::dbpg::fabricWriterDB >             fabricDB;
    std::unique_ptr<tmk::dbpg::fabricWriterWinnum >         fabricWinnum;
    std::unique_ptr<tmk::dbpg::Writer>                      pWriter(nullptr);
  
    std::unique_ptr<tmk::dbpg::Connection_toDB>             connectionDB;
    std::unique_ptr<tmk::dbpg::DBWorker_RB>                 dbworker_rb;
      
    std::unique_ptr<tmk::remoting::SoA>                     client_pSoa;
    std::unique_ptr<tmk::remoting::LocalSoA>                serverSOA;
    std::unique_ptr<tmk::remoting::IRemoteChannelManager>   pChManager;
    std::unique_ptr<tmk::remoting::IRemoteResourceRegister> pResourceRegister;
    std::unique_ptr<SourcesHolder>                          src_holder;

    std::string nameResource = "rpc_ports_serverDBPostgresql_pool3";
    std::string nameRequiredResource_forService  = "datasenderPort_forConnecting_datasenderDB_and_datasenderWinnum";
    FINALLY(      
                if(fabricDB)
                {           
                    fabricDB.reset();
                    connectionDB.reset();
                }                        
                if (fabricWinnum)
                {
                    fabricWinnum.reset();
                }
                if (pResourceRegister)
                {
                    pResourceRegister->release(nameRequiredResource_forService, getpid());
                
                }
           );              

    [[maybe_unused]] auto& ref_holderDBworker = Holder_DBWorker::get_instance();
    data_InitStateDB dataDB;   // here save required data from DB Postgresql, max index from DB 
    
    {
        state::StateTracker tracker;
        tracker.Configure()
        .AddStage<state::ApplicationStates::Initialized>([&, argc, argv]() 
        {
            LOGSCOPE("[datasender_toWinnum_Postgresql]: initialization phase");
            auto Options = tp::parsing_programm_options(argc, argv);
            COMMON_ASSERT(!Options, false, "[datasender_toWinnum_Postgresql]: Some options not specified");
            dataSenderOptions = *Options;

            //--- get settings from config ---
            tmk_config::Configuration::Reset();
            tmk_config::Configuration::Load(dataSenderOptions.getConfigFile());
            loadedServerSettings   = static_cast<const ServerSettings&>(Configuration::Instance().getByTag(ServerSettings::configType));
            loadedServerDBSettings = static_cast<const DBconnection_Config&>(Configuration::Instance().getByTag(DBconnection_Config::configType));
            loadedChannelSettings  = static_cast<const ChannelSettings&>(Configuration::Instance().getByTag(ChannelSettings::configType));
            loadedwinnumConfig     = static_cast<const WinnumConnection_Config&>(Configuration::Instance().getByTag(WinnumConnection_Config::configType));                                
           
            obj_type            = loadedServerDBSettings.get_type_Object_inObservableType();
            str_obj_type        = loadedServerDBSettings.get_type_Object();
            connectionDB.reset(new tmk::dbpg::Connection_toDB(loadedServerDBSettings));

            showCurrentMode(dataSenderOptions.mode);
            // --- init fabric and writer ---
            switch (dataSenderOptions.mode)
            {
                case tp::MODE_MIDDLE_BLOCKDB::MODE_DB_RB :
                {
                    try{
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
                    }
                    catch (const DBPGException& err)
                    {
                        TRACE_N_CONSOLE(ERROR, "[datasender_toWinnum_Postgresql] error: %s", err.what());
                        throw;
                    }
                    catch(...)
                    {
                        TRACE_N_CONSOLE(ERROR, "[datasender_toWinnum_Postgresql mode DB ]  fabricDB GENERAL ERROR -- unknown reason --- (hint: try to check connection to DB!)");
                        throw;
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
                default:
                { 
                    break;
                }
            } // end switch
        })

        // --- start application ---
        .AddStage<state::ApplicationStates::Started>([&]() 
        {
            
             
            TRACE_N_CONSOLE(INFO, "[datasender_toWinnum_Postgresql]: Starting....");
            TRACE(INFO, "[datasender_toWinnum_Postgresql]: Getting run mode...");
            auto runMode = dataSenderOptions.getBlockRunningMode();
            switch (runMode)
            {
               
                case tmk::common::BlockRunningMode::Infrastructure: 
                {
                    // --- made some delay for start dataSenderOptions (Winnum), because dataSenderOptions (DB) should be start first
                    if (MODE_MIDDLE_BLOCKDB::MODE_WINNUM_RB == dataSenderOptions.mode)
                    {
                        int time_for_delay_in_ms = 100;
                        std::chrono::milliseconds timespan(time_for_delay_in_ms);
                        std::this_thread::sleep_for(timespan);
                    }
                    //--- get ringbuffer [1]--
                    TRACE_N_CONSOLE(INFO, "[datasender_toWinnum_Postgresql]: start block get ringbuffer from SOA [0]....");
                    
                    TRACE(INFO, "[datasender_toWinnum_Postgresql]: Constructing client_pSoa");
                    tmk::remoting::SoAArgs soa_args = { 
                                                          .url         = loadedServerSettings.getMainSoaAddress(),
                                                          .port        = loadedServerSettings.getMainSoaPort(),
                                                          .concurrency = loadedServerSettings.getMainSoaConcurrency()
                                                      };

                    TRACE_N_CONSOLE(INFO,"[datasender_toWinnum_Postgresql]: main soa port: %d ", loadedServerSettings.getMainSoaPort());
        
                    client_pSoa  = std::make_unique<tmk::remoting::SoA>(std::move(tmk::remoting::SoA::ConnectToServer(soa_args)));
                    TRACE(INFO, "[datasender_toWinnum_Postgresql]: client_pSoa->CreateInterface ...");
                    tmk::remoting::IRemoteChannelManager *pIface = client_pSoa->CreateInterface<tmk::remoting::IRemoteChannelManager>();
                    tmk::remoting::IRemoteResourceRegister* premoteRegister = nullptr;
                    premoteRegister = client_pSoa->CreateInterface<tmk::remoting::IRemoteResourceRegister>();

                    pResourceRegister.reset(premoteRegister);
                    pChManager.reset(pIface);
                    TRACE_N_CONSOLE(INFO, "[DEBUGINFO] [datasender_toWinnum_Postgresql]  before port_serverPostgresqlDB :  %d", port_serverPostgresqlDB.value() );

                    // --- if server ---
                    if (MODE_MIDDLE_BLOCKDB::MODE_DB_RB == dataSenderOptions.mode)
                    {
                        port_serverPostgresqlDB = pResourceRegister->acquire(nameResource, nameRequiredResource_forService, getpid() );
                    }

                    // --- if client ---
                    if (MODE_MIDDLE_BLOCKDB::MODE_WINNUM_RB == dataSenderOptions.mode)
                    {
                        port_serverPostgresqlDB = pResourceRegister->getById(nameRequiredResource_forService);
                    }
                    
                    if (port_serverPostgresqlDB)
                    {
                        TRACE_N_CONSOLE(INFO, "[DEBUGINFO] [datasender_toWinnum_Postgresql]  port_serverPostgresqlDB is exist :  %d", *port_serverPostgresqlDB );    
                    }
                    else
                    {
                        TRACE_N_CONSOLE(INFO, "[DEBUGINFO] [datasender_toWinnum_Postgresql]  port_serverPostgresqlDB is not exist ");    
                    }

                    TRACE_N_CONSOLE(INFO, "[DEBUGINFO] [datasender_toWinnum_Postgresql]  after port_serverPostgresqlDB :  %d", port_serverPostgresqlDB.value() );

                    TRACE(INFO, "[datasender_toWinnum_Postgresql]: Interface connected..");
                    src_holder.reset(new SourcesHolder(loadedChannelSettings, pIface));
                    
                    TRACE(INFO, "[datasender_toWinnum_Postgresql]: Constructing RBHolder...");
                    TRACE_N_CONSOLE(INFO, "[datasender_toWinnum_Postgresql]: start block ringbuffer.... mode : %s", ModeMiddleBlockDB2String(dataSenderOptions.mode) ); 
                 
                    src_holder->OpenSources({dataSenderOptions.nameRB});
                    
                    // --- init and create dbworker_rb ---
                    dbworker_rb.reset(new tmk::dbpg::DBWorker_RB(dataSenderOptions.mode,
                                                                 loadedServerDBSettings,
                                                                 (*src_holder)[dataSenderOptions.nameRB],
                                                                 maxNumObjects_inQueue, pWriter.get()));
                    //--- made local server SOA [1]---
                    if (MODE_MIDDLE_BLOCKDB::MODE_DB_RB == dataSenderOptions.mode)
                    {
                        TRACE_N_CONSOLE(INFO, "[DEBUGINFO] [datasender_toWinnum_Postgresql] mode: MODE_DB_RB,  will use  port:  %u", boost::numeric_cast<unsigned int>(port_serverPostgresqlDB.value()) );
                        // port_IRemoteDatasender
                        rem::SoAArgs server_args={ 
                                                    .url         = loadedServerDBSettings.get_serverDB_soa_address(),           // "127.0.0.1",
                                                    // .port        = loadedServerDBSettings.get_serverDB_soa_port(),            // 43001,
                                                    .port        = boost::numeric_cast<unsigned int>(port_serverPostgresqlDB.value()),  // 43001,
                                                    .concurrency = loadedServerDBSettings.get_serverDB_soa_concurrency()        // 1
                                                 };
                        // rem::LocalSoA serverSOA(server_args);
                        serverSOA.reset(new tmk::remoting::LocalSoA(server_args));
                         
                        // --- experimentalA [1]---
                        // --- now make init Holder_DBWorker
                        ref_holderDBworker.set_pointerDBWorker_RB(dbworker_rb.get());
                        // --- experimentalA [2]---
                    }
                    //--- get ringbuffer [2]--
                        
                        
                    //--- made client dataSenderOptions if  dataSenderOptions.mode == MODE_WINNUM_RB [1]--- 
                    if (MODE_MIDDLE_BLOCKDB::MODE_WINNUM_RB == dataSenderOptions.mode)
                    {

                        try
                        {

                            int how_many_times_we_will_retry = 5;      // max number of retry
                            int numberRetry                  = 0;      // counter of retry
                            int time_between_retry_ms        = 1000;   // time between attempts wait for starting datasender_toWinnum_Postgresql] mode: MODE_DB_RB
                             std::chrono::milliseconds wait_timeout_in_ms(how_many_times_we_will_retry * time_between_retry_ms);  // wait 5 sec
                            // --- lambda for provide start's Index of DB---
                            auto get_DBstartsIndexes ([&]()-> bool
                            {
                            
                                TRACE_N_CONSOLE(INFO, "[DEBUGINFO] [datasender_toWinnum_Postgresql] mode: MODE_WINNUM_RB,  start to init args to connect DatasenderDB" ); 
                                TRACE_N_CONSOLE(INFO, "[DEBUGINFO] [datasender_toWinnum_Postgresql] will send port_serverPostgresqlDB: %d ", port_serverPostgresqlDB.value() ); 
                                bool result_operation            = false;
                               
                                int count = 1;
                                std::optional<RetBundle> opt = std::make_tuple( port_serverPostgresqlDB.value(),
                                                                                std::ref(loadedServerDBSettings),
                                                                                // std::ref(client_pSoa_datasender),
                                                                                // std::ref(pProvider_ofStartsIndexesDB),
                                                                                std::ref(result_operation),
                                                                                std::ref(selected_date),
                                                                                std::ref(number_objects_on_date),
                                                                                std::ref(max_id_for_selected_object_type),
                                                                                std::ref(max_id_global),
                                                                                std::ref(number_errors_objects_on_date),
                                                                                std::ref(max_id_from_table_errors_collection)
                                                                              );
                                for (numberRetry = 0; numberRetry < how_many_times_we_will_retry; numberRetry++)
                                {
                                    TRACE_N_CONSOLE(INFO, "[datasender_toWinnum_Postgresql] mode: MODE_WINNUM_RB,  try to get info from datasenderDB (mode: MODE_DB_RB), count : %d", count ); 
                                    // --- wait for startingDB
                                    std::chrono::milliseconds timespan(time_between_retry_ms);
                                    std::this_thread::sleep_for(timespan);
                                    
                                    // func_try_to_connect_toDB(opt);
                                    try
                                    {
                                        TRACE_N_CONSOLE(INFO,"[datasender_toWinnum_Postgresql MODE_WINNUM_RB]: before ");
                                        //bool cond = false;
                                        auto res = (neosmart::WaitForEvent(interruptedEvent, 0)==WAIT_TIMEOUT);
                                        {
                                            TRACE_N_CONSOLE(INFO,"[datasender_toWinnum_Postgresql MODE_WINNUM_RB]: try to get indexes");
                                            func_try_to_connect_toDB(opt);
                                        }

                                        TRACE_N_CONSOLE(INFO,"[datasender_toWinnum_Postgresql MODE_WINNUM_RB]: inner res = %s", (res)? "true" : "false"  );
                                        


                                        // COMMON_ASSERT(cond!=WAIT_TIMEOUT,true,"waiting for starting process: func_try_to_connect_toDB timed out" );
                                    }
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
                                    
                                    
                                    if (result_operation)
                                    {
                                        TRACE_N_CONSOLE(INFO, "[datasender_toWinnum_Postgresql] mode: MODE_WINNUM_RB,  i get connection to datasenderDB (mode: MODE_DB_RB) and got all the necessary information, proceeded to general procedure - to send data to Winnum" ); 
                                        break;
                                    }
                                    else if (count == how_many_times_we_will_retry)
                                    {
                                         TRACE_N_CONSOLE(INFO, "[datasender_toWinnum_Postgresql] mode: MODE_WINNUM_RB,  will start general process, i'll assign to number_objects_on_date  = 0,max_id_for_selected_object_type = 0, max_id_global = 0 " ); 
                                    }
                                    ++count;
                                }
                                dataDB.datasender_DB_sendThisData      = result_operation;
                                TRACE_N_CONSOLE(INFO, "[datasender_toWinnum_Postgresql]:server DB is ready and reply:  %s", (dataDB.datasender_DB_sendThisData)? "true" : "false"); 
                                if (!result_operation)
                                {
                                    TRACE_N_CONSOLE(INFO, "[datasender_toWinnum_Postgresql]: can't read DB, error  %d", result_operation); 
                                }
                                else
                                {
                                    TRACE_N_CONSOLE(INFO, "[datasender_toWinnum_Postgresql]: read DB, on date            : %s,  number_objects_on_date          :  %zu", selected_date, number_objects_on_date); 
                                    TRACE_N_CONSOLE(INFO, "[datasender_toWinnum_Postgresql]: read DB, for object type    : %s,  max_id_for_selected_object_type :  %zu", str_obj_type,  max_id_for_selected_object_type); 
                                    TRACE_N_CONSOLE(INFO, "[datasender_toWinnum_Postgresql]: read DB, without object type: - ,  max_id_global                   :  %zu", max_id_global); 
                                }
                                dataDB.max_id_for_selected_object_type     = max_id_for_selected_object_type;
                                dataDB.number_objects_on_date              = number_objects_on_date;
                                dataDB.max_id_global                       = max_id_global;
                                dataDB.datasender_DB_sendThisData          = result_operation;
                                dataDB.number_errors_objects_on_date       = number_errors_objects_on_date;
                                dataDB.max_id_from_table_errors_collection = max_id_from_table_errors_collection;
                                dbworker_rb->set_init_struct(dataDB);
                                return result_operation;
                            });  // end lambda get_DBstartsIndexes
                            
                            TRACE_N_CONSOLE(INFO,"[datasender_toWinnum_Postgresql MODE_WINNUM_RB]: before out_res"); 
                            auto out_res = (neosmart::WaitForEvent(interruptedEvent, wait_timeout_in_ms.count())==WAIT_TIMEOUT);
                            {
                                std::future<bool> fut;
                                fut = std::async(get_DBstartsIndexes);
                            } 
                            TRACE_N_CONSOLE(INFO,"[datasender_toWinnum_Postgresql MODE_WINNUM_RB]: out_res = %s", (out_res)? "true" : "false"  ); 
                        }
                        catch(const tmk::common::error::RuntimeError &err)
                        {
                             TRACE_N_CONSOLE(INFO, "[datasender_toWinnum_Postgresql  MODE_WINNUM_RB]: exception  from func_try_to_connect_toDB: %s", err.what());
                        }
                        catch(...)
                        {
                            TRACE_N_CONSOLE(ERROR,"[datasender_toWinnum_Postgresql  MODE_WINNUM_RB]: unknow exeception was caught");
                            neosmart::SetEvent(interruptedEvent);
                            //throw;
                        }
                        
                    }     // get data from DB 
                    break;
                }         // end case Infrastructure
                        
                case tmk::common::BlockRunningMode::Standalone:
                {
                    src_holder.reset(new SourcesHolder(loadedChannelSettings));
                    src_holder->OpenSources({dataSenderOptions.nameRB});
                    break;
                } // end case Standalone
            }     // end switch
    
            showCurrentMode(dataSenderOptions.mode); 
            try
            {
                {
                    std::chrono::milliseconds value_time = 500ms;
                    // --- main work cycle ---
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
              
            neosmart::WaitForEvent(interruptedEvent);
            
            src_holder.reset();
            pChManager.reset();
            pResourceRegister.reset();
            client_pSoa.reset();
            serverSOA.reset();

            //    client_pSoa_datasender.reset();
            //    pProvider_ofStartsIndexesDB.reset();
            TRACE_N_CONSOLE(INFO, "[datasender_toWinnum_Postgresql] : shutdowned...");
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

    if (mode == tp::MODE_MIDDLE_BLOCKDB::MODE_DB_RB)
    {
        TRACE_N_CONSOLE(INFO, "[datasender_toWinnum_Postgresql]: We will work with DB Postgresql get object from ringbuffer, mode = %s", ModeMiddleBlockDB2String(mode));
        return;
    }
    if (mode == tp::MODE_MIDDLE_BLOCKDB::MODE_WINNUM_RB)
    {
        TRACE_N_CONSOLE(INFO, "[datasender_toWinnum_Postgresql]: We will work with WINNUM get object from ringbuffer, mode = %s", ModeMiddleBlockDB2String(mode)); 
        return;
    }
    else
    {
        TRACE_N_CONSOLE(INFO, "[datasender_toWinnum_Postgresql]: mode undefined!, mode = %s", ModeMiddleBlockDB2String(mode)); 
        return;
    }
}


void func_try_to_connect_toDB (std::optional<RetBundle>& retBundle)
{
    auto [   port_serverPostgresqlDB,
             loadedServerDBSettings,
             // client_pSoa_datasender,
             // pProvider_ofStartsIndexesDB,
             result_operation,
             selected_date,
             number_objects_on_date,
             max_id_for_selected_object_type,
             max_id_global,
             number_errors_objects_on_date,
             max_id_from_table_errors_collection
         ] = *retBundle;

    std::unique_ptr<tmk::remoting::SoA>                   client_pSoa_datasender;
    std::unique_ptr<tmk::remoting::IRemoteDatasender>     pProvider_ofStartsIndexesDB;
    
    try 
    {
        // unsigned int iport = boost::numeric_cast<unsigned int>(port_serverPostgresqlDB);
        auto iport = boost::numeric_cast<unsigned short>(port_serverPostgresqlDB);
        TRACE_N_CONSOLE(INFO, "[DEBUGINFO] [datasender_toWinnum_Postgresql] mode: MODE_DB_RB,  port_serverPostgresqlDB: %d", iport ); 
        rem::SoAArgs server_args={ 
                                   .url         = loadedServerDBSettings.get_serverDB_soa_address(),          // "127.0.0.1",
                                   // .port        = loadedServerDBSettings.get_serverDB_soa_port(),          // 43001,
                                   // .port        = boost::numeric_cast<unsigned int>(port_serverPostgresqlDB), // 43001,
                                   .port = iport,
                                   .concurrency = loadedServerDBSettings.get_serverDB_soa_concurrency()        // 1
                                 };
        
        TRACE_N_CONSOLE(INFO, "[datasender_toWinnum_Postgresql] mode: MODE_DB_RB,  get pointer to interface IRemoteDatasender" ); 
        // --- construct client ---
        client_pSoa_datasender = std::make_unique<tmk::remoting::SoA>(std::move(tmk::remoting::SoA::ConnectToServer(server_args)));
        rem::IRemoteDatasender* pIface_datasender = client_pSoa_datasender->CreateInterface<rem::IRemoteDatasender>();
        // //(void)pIface_datasender;
        pProvider_ofStartsIndexesDB.reset(pIface_datasender);
        TRACE_N_CONSOLE(INFO, "[datasender_toWinnum_Postgresql] mode: MODE_DB_RB,  get data from DatasenderDB" ); 
        result_operation = pProvider_ofStartsIndexesDB->get_dataDB_withSinglton( selected_date,
                                                                                 number_objects_on_date,
                                                                                 max_id_for_selected_object_type,
                                                                                 max_id_global,
                                                                                 number_errors_objects_on_date,
                                                                                 max_id_from_table_errors_collection
                                                                                  );

        TRACE_N_CONSOLE(INFO, "----------------------------------------------------------------------");
        TRACE_N_CONSOLE(INFO, "[DEBUG] soa_address                          : %s",loadedServerDBSettings.get_serverDB_soa_address() );
        // TRACE_N_CONSOLE(INFO, "[DEBUG] soa_port                             : %d",loadedServerDBSettings.get_serverDB_soa_port() );
        TRACE_N_CONSOLE(INFO, "[DEBUG] soa_port                             : %d",iport );
        TRACE_N_CONSOLE(INFO, "[DEBUG] soa_concurrency                      : %zu",loadedServerDBSettings.get_serverDB_soa_concurrency() );
        TRACE_N_CONSOLE(INFO, "[DEBUG] result_operation                     : %s",(result_operation)? "true" : "false" );
        TRACE_N_CONSOLE(INFO, "[DEBUG] selected_date                        : %s",selected_date );
        TRACE_N_CONSOLE(INFO, "[DEBUG] number_objects_on_date               : %d",number_objects_on_date );
        TRACE_N_CONSOLE(INFO, "[DEBUG] max_id_for_selected_object_type      : %d",max_id_for_selected_object_type );
        TRACE_N_CONSOLE(INFO, "[DEBUG] max_id_global                        : %d",max_id_global );
        TRACE_N_CONSOLE(INFO, "[DEBUG] number_errors_objects_on_date        : %d",number_errors_objects_on_date );
        TRACE_N_CONSOLE(INFO, "[DEBUG] max_id_from_table_errors_collection  : %d",max_id_from_table_errors_collection );
        TRACE_N_CONSOLE(INFO, "----------------------------------------------------------------------");
        
        pProvider_ofStartsIndexesDB.reset();
        client_pSoa_datasender.reset();
    }
    catch(rpc::system_error& err)
    {
        TRACE_N_CONSOLE(INFO, "[datasender_toWinnum_Postgresql] mode: MODE_DB_RB,  get exception rpc::system_error,  ... %s", err.what() ); 
        max_id_for_selected_object_type = 0;
        number_objects_on_date          = 0;
        max_id_global                   = 0;
        number_errors_objects_on_date   = 0;
        max_id_from_table_errors_collection = 0;
        result_operation                = false;
    }
    catch( ... )
    {
        TRACE_N_CONSOLE(INFO, "[datasender_toWinnum_Postgresql] mode: MODE_DB_RB,  get exception unknown ... " ); 
        max_id_for_selected_object_type = 0;
        number_objects_on_date          = 0;
        max_id_global                   = 0;
        number_errors_objects_on_date   = 0;
        max_id_from_table_errors_collection = 0;
        result_operation                = false;
    }
} // end func: func_try_to_connect_toDB()



