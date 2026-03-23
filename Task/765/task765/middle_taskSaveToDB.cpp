#define PROG_LIBSTORAGE
#include <libdataSender/middle_taskSaveToDB_options.h>              // boost options
#include <libdataSender/class_DBWorker.h>                           // worker singlton hold one instance of connection to the DB
#include <libdataSender/class_DBWorker_RB.h>
#include <libcommon/ServerSettings.h>
#include <dbpg/tmk_fabricWriterDB.h>
#include <dbpg/tmk_fabricWriterWinnum.h>
#include <libcommon/Result.h>
#include <libinfrastructure/channel_manager/SourcesHolder.h>

#include <storage/sqlite_interop/load_configFile.h>
#include <storage/sqlite_interop/create_configFile.h>

#include <libcommon/config_factory.h>
#include <libcommon/configurator.h>
#include <libcommon/config_exceptions.h>
#include <libcommon/ServerSettings.h>
#include <libcommon/DBconnection_Config.h>
#include <libcommon/WinnumConnection_Config.h>
#include <libcommon/SQLiteConnection_Config.h>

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
#include <cstdio>  // fprintf
#include <utility> // for using std::pair
#include <sstream> // for using ss stringstream
#include <list>

// --- for rpc  --- 
#include <libinfrastructure/channel_manager/OutputRBHolder.h>
#include <libinfrastructure/state_tracking/StateTracker.h>
#include <pevents/pevent_wrapper.h>

using namespace std::literals::chrono_literals;
// #include <storage/RingBuffer.h>
// #include <storage/RingBufferReader.h>
// #include <storage/RingBufferWriter.h>



// general instruction in finish of programm
//void process_handler(int sig);

//  --- store struct Result in Postgresql  ---
// ./storage_client_saveToDB --DB --nameRB=ringbuffer_result  --nameSegment=segment_result  --config=config.json
//  --- send struct Result in Winnum ---
// ./storage_client_saveToDB --Winnum   --nameRB=ringbuffer_result  --nameSegment=segment_result  --config=config.json

using tmk::common::configuration::Configuration;
using tmk::common::configuration::ChannelSettings;
using tmk::common::configuration::ServerSettings;
using tmk::common::configuration::DBconnection_Config;
using tmk::common::configuration::WinnumConnection_Config;
using tmk::program_options::DatasenderOptions;
using tmk::infrastructure::channel_manager::RBHolder;

using namespace tmk::infrastructure;
using namespace tmk::infrastructure::channel_manager;
namespace tmk_config = tmk::common::configuration;
namespace tc = tmk::configData;
namespace tp = tmk::program_options;

void showCurrentMode(tmk::program_options::MODE_MIDDLE_BLOCKDB mode);


int main(int argc, char* argv[])
{
    INITLOGGER
    tmk::PEvent interruptedEvent(true, false);

    
    // std::string nameRB;
    // std::string nameSegment;
    // std::string name_config; // = "config.json";

    tmk::common::Result temp_result; 
    size_t maxSizeObject = sizeof(temp_result);   // maxSizeObject
    size_t maxNumObjects         = 1000;          // maxNumObjects
    size_t maxReaders            = 10;
    size_t maxNumObjects_inQueue = 100;

    DatasenderOptions dataSenderOptions;
    auto loadedServerSettings   = ServerSettings();
    auto loadedServerDBSettings = DBconnection_Config();
    ChannelSettings         loadedChannelSettings; // for getting pair names: RingBufferName <-> SegmentName
    WinnumConnection_Config loadedwinnumConfig;
    std::list<std::string> list_nameRB;

    // --- start ---
    {
//<<<<<<< HEAD
        state::StateTracker tracker;
        tracker.Configure()
        // --- init application ---
        .AddStage<state::ApplicationStates::Initialized>([&, argc, argv]() 
        {
            LOGSCOPE("[datasender_toWinnum_Postgresql]: initialization phase");
            auto Options = tp::parsing_programm_options(argc, argv);
            COMMON_ASSERT(!Options, false, "[datasender_toWinnum_Postgresql]: Some options not specified");
            dataSenderOptions = *Options;
            // TRACE_N_CONSOLE(INFO, "[datasender_toWinnum_Postgresql]: will use RBname: %s", dataSenderOptions.nameRB  );
            //    CONSOLE ("[datasender_toWinnum_Postgresql DEBUG] :  dataSenderOptions.nameRB      : %s", dataSenderOptions.nameRB     ); 
            //    CONSOLE ("[datasender_toWinnum_Postgresql DEBUG] :  dataSenderOptions.nameSegment : %s", dataSenderOptions.nameSegment); 
            


            // --- read config sections ---
            tmk_config::Configuration::Reset();
            tmk_config::Configuration::Load(dataSenderOptions.getConfigFile());
            loadedServerSettings   = static_cast<const ServerSettings&>(Configuration::Instance().getByTag(ServerSettings::configType));
            loadedServerDBSettings = static_cast<const DBconnection_Config&>(Configuration::Instance().getByTag(DBconnection_Config::configType));
            loadedChannelSettings  = static_cast<const ChannelSettings&>(Configuration::Instance().getByTag(ChannelSettings::configType));
            loadedwinnumConfig     = static_cast<const WinnumConnection_Config&>(Configuration::Instance().getByTag(WinnumConnection_Config::configType));                                
            // loadedwinnumConfig
        })
        // --- start application ---
        .AddStage<state::ApplicationStates::Started>([&]() 
//=======

//    if (
//        (mode == tp::MODE_MIDDLE_BLOCKDB::MODE_DB_RB)     ||
//        (mode == tp::MODE_MIDDLE_BLOCKDB::MODE_WINNUM_RB)
//       )
//    {
//
//        tmk::configData::JsonInfoBlocks config_blocks(name_config);
        
        
//>>>>>>> d5ceddaa83fbe5772c1c90c9f860aef9efb664eb
        {
            std::unique_ptr<tmk::dbpg::fabricWriterDB > fabricDB;
            std::unique_ptr<tmk::dbpg::fabricWriterWinnum > fabricWinnum;
            TRACE_N_CONSOLE(INFO, "[datasender_toWinnum_Postgresql]: Starting....");
            std::unique_ptr<tmk::remoting::SoA> pSoa;
            std::unique_ptr<tmk::remoting::IRemoteChannelManager> pChManager;
            //RBHolder rbHolder;
            std::unique_ptr<SourcesHolder> src_holder;
            TRACE(INFO, "[datasender_toWinnum_Postgresql]: Getting run mode...");
            auto runMode = dataSenderOptions.getBlockRunningMode();
            switch (runMode)
            {
                case tmk::common::BlockRunningMode::Infrastructure: 
                {
                    TRACE(INFO, "[datasender_toWinnum_Postgresql]: Constructing soa");
                    tmk::remoting::SoAArgs soa_ep = 
                    {
                        .url  = loadedServerSettings.getMainSoaAddress(),
                        .port = loadedServerSettings.getMainSoaPort(),
                        .concurrency = loadedServerSettings.getMainSoaConcurrency()
                    };
                    pSoa = std::make_unique<tmk::remoting::SoA>(std::move(tmk::remoting::SoA::ConnectToServer(soa_ep)));
                    TRACE(INFO, "[datasender_toWinnum_Postgresql]: Connected to soa...");
                         auto *pIface = pSoa->CreateInterface<tmk::remoting::IRemoteChannelManager>();
                         pIface->registerChannel(dataSenderOptions.nameRB, ::getpid(), false, dataSenderOptions.nameSegment); // i don't nead create new ringbuffer so turn off this line
                         pChManager.reset(pIface);
                    TRACE(INFO, "[datasender_toWinnum_Postgresql]: Interface connected..");
                    src_holder.reset(new SourcesHolder(loadedChannelSettings,pIface));
                    TRACE(INFO, "[datasender_toWinnum_Postgresql]: Constructing RBHolder...");
                    break;
                }
                case tmk::common::BlockRunningMode::Standalone:
                {
                    
                    // rbHolder = RBHolder(loadedChannelSettings, {dataSenderOptions.nameRB}, true, false);
//                    rbHolder = RBHolder(loadedChannelSettings, {dataSenderOptions.nameRB}, false, true);
                    src_holder.reset(new SourcesHolder(loadedChannelSettings));
                    break;
                }
            }  // end switch

            showCurrentMode(dataSenderOptions.mode); 
            // --- main programm section ---
            // if ((mode == tp::MODE_MIDDLE_BLOCKDB::MODE_DB_RB) || (mode == tp::MODE_MIDDLE_BLOCKDB::MODE_WINNUM_RB) )
            src_holder->OpenSources({dataSenderOptions.nameRB});
            std::future<void> fut;
            fut = std::async([&]()
            {

            try {
                    std::unique_ptr<tmk::dbpg::fabricWriterDB >     fabricDB;
                    std::unique_ptr<tmk::dbpg::fabricWriterWinnum > fabricWinnum;
                    {
                        tmk::dbpg::Writer* pWriter;
                        switch (dataSenderOptions.mode)
                        {
                            case tp::MODE_MIDDLE_BLOCKDB::MODE_DB_RB :
                                    {
                                        fabricDB.reset(new tmk::dbpg::fabricWriterDB(loadedServerDBSettings ));
                                        pWriter = &(fabricDB->create() );
                                        break;
                                    }
                            case tp::MODE_MIDDLE_BLOCKDB::MODE_WINNUM_RB :
                                    {
                                        fabricWinnum.reset(new tmk::dbpg::fabricWriterWinnum(loadedwinnumConfig, loadedServerDBSettings.get_type_Object_inObservableType() ));
                                        pWriter = &(fabricWinnum->create() );
                                        break;
                                    }
                            default:{ 
                                      break;
                                    }
                        }

                        
                        tmk::dbpg::DBWorker_RB dbworker_rb(   dataSenderOptions.mode,
                                                              loadedServerDBSettings,
                                                              (*src_holder)[dataSenderOptions.nameRB],
                                                              maxNumObjects_inQueue, *pWriter);

                        std::chrono::milliseconds value_time = 500ms;
                        while(neosmart::WaitForEvent(interruptedEvent,10)==WAIT_TIMEOUT)
                        {
                            dbworker_rb.WorkWithObjectNonStatic(value_time.count());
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
            pSoa.reset();
            // TRACE_N_CONSOLE(ERROR, "[datasender_toWinnum_Postgresql] : shutting down...");
            TRACE_N_CONSOLE(ERROR, "[datasender_toWinnum_Postgresql] : shutdowned...");
        })
        .AddStage<state::ApplicationStates::Interrupted>( [&]() { neosmart::SetEvent(interruptedEvent); })
        .AddStage<state::ApplicationStates::Stopped>(     [&]() { neosmart::SetEvent(interruptedEvent); })
        .Commit()
        .Start();

    } // end lable --- start ---

    return 0;
}






// listen_port - number of listen port


void showCurrentMode(tmk::program_options::MODE_MIDDLE_BLOCKDB mode)
{
    if (mode == tp::MODE_MIDDLE_BLOCKDB::MODE_DB)
    {
        TRACE_N_CONSOLE(INFO, "[datasender_toWinnum_Postgresql]: We will work with DB get object from pipelene");    
    }
    if (mode == tp::MODE_MIDDLE_BLOCKDB::MODE_WINNUM)    
    {
        TRACE_N_CONSOLE(INFO, "[datasender_toWinnum_Postgresql]: We will work with WINNUM get object from pipelene");
    }
    if (mode == tp::MODE_MIDDLE_BLOCKDB::MODE_DB_RB)
    {
        TRACE_N_CONSOLE(INFO, "[datasender_toWinnum_Postgresql]: We will work with DB Postgresql get object from ringbuffer");
    }
    if (mode == tp::MODE_MIDDLE_BLOCKDB::MODE_WINNUM_RB)
    {
        TRACE_N_CONSOLE(INFO, "[datasender_toWinnum_Postgresql]: We will work with WINNUM get object from ringbuffer"); 
    }
}
