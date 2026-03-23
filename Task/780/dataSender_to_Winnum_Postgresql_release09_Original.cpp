#define PROG_LIBSTORAGE
#include <libdataSender/middle_taskSaveToDB_options.h>                 // boost options
#include <dbpg/DBPGException.h>
#include <libdataSender/class_DBWorker_RB.h>
#include <libcommon/ServerSettings.h>
#include <dbpg/tmk_fabricWriterDB.h>
#include <dbpg/tmk_fabricWriterWinnum.h>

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

    size_t maxNumObjects_inQueue = 100;                 // settings - number objects in queue 
    int ret_code = 0;
    DatasenderOptions dataSenderOptions;
    auto loadedServerSettings   = ServerSettings();
    auto loadedServerDBSettings = DBconnection_Config();
    ChannelSettings         loadedChannelSettings;      // for getting pair names: RingBufferName <-> SegmentName
    WinnumConnection_Config loadedwinnumConfig;
    std::list<std::string> list_nameRB;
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
        })
        // --- start application ---
        .AddStage<state::ApplicationStates::Started>([&]() 
        {
            TRACE_N_CONSOLE(INFO, "[datasender_toWinnum_Postgresql]: Starting....,cmd line options :%s",dataSenderOptions);
            std::unique_ptr<tmk::remoting::SoA> pSoa;
            std::unique_ptr<tmk::remoting::IRemoteChannelManager> pChManager;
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
                    pChManager.reset(pIface);
                    TRACE(INFO, "[datasender_toWinnum_Postgresql]: Interface connected..");
                    src_holder.reset(new SourcesHolder(loadedChannelSettings,pIface));
                    TRACE(INFO, "[datasender_toWinnum_Postgresql]: Constructing RBHolder...");
                    break;
                }
                case tmk::common::BlockRunningMode::Standalone:
                {
                    src_holder.reset(new SourcesHolder(loadedChannelSettings));
                    break;
                }
            }  // end switch

            showCurrentMode(dataSenderOptions.dataSenderMode); 
            // --- main programm section ---
            // if ((mode == tp::MODE_MIDDLE_BLOCKDB::MODE_DB_RB) || (mode == tp::MODE_MIDDLE_BLOCKDB::MODE_WINNUM_RB) )
            src_holder->OpenSources({dataSenderOptions.nameRB});


            // std::future<int> fut;
            auto fut_func = std::async([&,loadedServerDBSettings,loadedwinnumConfig]()
            {

                int return_code = 0; // 0 - all ok, 
                try 
                {
                    
                    std::unique_ptr<tmk::dbpg::fabricWriterDB >     fabricDB;
                    std::unique_ptr<tmk::dbpg::fabricWriterWinnum > fabricWinnum;
                    std::unique_ptr<tmk::dbpg::Connection_toDB>     connectionDB/*(loadedServerDBSettings)*/;   // made connection to DB Postgresql
                    FINALLY(
                        if(fabricDB)
                        {
                            fabricDB.reset();
                            connectionDB.reset();
                        }
                    );
                    {
                        std::unique_ptr<tmk::dbpg::Writer> pWriter(nullptr);
                        switch (dataSenderOptions.dataSenderMode)
                        {
                            case tp::MODE_MIDDLE_BLOCKDB::MODE_DB_RB :
                                    {
                                        connectionDB.reset(new tmk::dbpg::Connection_toDB(loadedServerDBSettings));
                                        fabricDB.reset(new tmk::dbpg::fabricWriterDB(*connectionDB, loadedServerDBSettings ));
                                        pWriter.reset(fabricDB->create() );
                                        break;
                                    }
                            case tp::MODE_MIDDLE_BLOCKDB::MODE_WINNUM_RB :
                                    {
                                        fabricWinnum.reset(new tmk::dbpg::fabricWriterWinnum(loadedwinnumConfig, loadedServerDBSettings.get_type_Object_inObservableType() ));
                                        pWriter.reset(fabricWinnum->create() );
                                        break;
                                    }
                            default:{ 
                                    COMMON_ASSERT(true,false,"unknown mode %d",dataSenderOptions.dataSenderMode);
                                    break;
                                    }
                        }
                        CUSTOM_ASSERT_WITH_ARGS(DBPGException,(fmt::v7::format("writer {0:p},mode is {1} ",(void*)pWriter.get(),dataSenderOptions.dataSenderMode)),pWriter!=nullptr,true);
                        tmk::dbpg::DBWorker_RB dbworker_rb(   dataSenderOptions.dataSenderMode,
                                                              loadedServerDBSettings,
                                                              (*src_holder)[dataSenderOptions.nameRB],
                                                              maxNumObjects_inQueue, pWriter.get());

                        // std::chrono::milliseconds value_time = 500ms;
                        std::chrono::milliseconds value_time = 500ms;
                        while(neosmart::WaitForEvent(interruptedEvent,10)==WAIT_TIMEOUT)
                        {
                            try
                            {
                                dbworker_rb.WorkWithObjectNonStatic(value_time.count());
                                
                            }
                            // --- here should be process over all errors from exceptions of lib dbpg, this is last level of processing exceptions in cycle
                            catch(const DBPGException& ex)
                            {
                                TRACE(WARNING,"[datasender_toWinnum_Postgresql]: get exception  DBPGException in cycle :\"%s\"",ex.what());
                            }
                            catch(const std::exception& ex) 
                            {
                                TRACE(WARNING,"[datasender_toWinnum_Postgresql]: get std::exception exception in cycle :\"%s\"",ex.what());
                            }
                            catch(...)
                            {
                                TRACE(WARNING,"[datasender_toWinnum_Postgresql]: get unknown exception  DBPGException in cycle");
                            }
                        }
                    }
                } // end try --- end main programm section---
                catch(const DBPGException& ex)
                {
                    TRACE(INFO,"[datasender_toWinnum_Postgresql]: DBPGException exception was caught:\"%s\"",ex.what());
                    return_code = -1;
                }
                catch(const std::exception& ex)
                {
                    TRACE(INFO,"[datasender_toWinnum_Postgresql]: exception was caught:\"%s\"",ex.what());
                    return_code = -1;
                }
                catch (...)
                {
                    TRACE(INFO,"[datasender_toWinnum_Postgresql]: unknow exeception was caught");
                    return_code = -1;
                }
                return return_code;
            });   // end fut = std::async([&])

            
            ret_code = fut_func.get();
            neosmart::WaitForEvent(interruptedEvent);
            src_holder.reset();
            pChManager.reset();
            pSoa.reset();
            TRACE_N_CONSOLE(INFO, "[datasender_toWinnum_Postgresql] : shutdowned...");
        })
        .AddStage<state::ApplicationStates::Interrupted>( [&]() { neosmart::SetEvent(interruptedEvent); })
        .AddStage<state::ApplicationStates::Stopped>(     [&]() { neosmart::SetEvent(interruptedEvent); })
        .Commit()
        .Start();

    } // end lable --- start ---

    return ret_code;
}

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
