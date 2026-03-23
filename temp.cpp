
boost::process::child& ProcessTracker::Launch()
{
    _state = ProcessState::StartingUp;
    _trackingThread = std::thread(&ProcessTracker::TrackingRoutine,this);
    auto res = neosmart::WaitForEvent(_startedEvent,std::chrono::milliseconds(10*1000).count());
    COMMON_ASSERT(res!=WAIT_TIMEOUT,true,"waiting for starting process \"{}\" for node \"{}\" timed out",_desc.getPath(),_desc.getNodeName());
    {
        std::scoped_lock lock(_childLck);
        return std::forward<boost::process::child&>(_child);
    }
}


 uint64_t milliseconds
 resourceregister

 
  catch (tmk::common::error::RuntimeError &e) {
                        TRACE_N_CONSOLE(INFO, "Exception on capture: %s", e.what());
                    }
                    
                    
                    
                    
                    
                    
                    
                    
                    
                    
                    
                    //------------------------------------------------
                    std::unique_ptr<tmk::dbpg::Connection_toDB>   connectionDB/*(loadedServerDBSettings)*/;   // made connection to DB Postgresql
                    
                     FINALLY(                                  // ***
                        if(fabricDB)                           // ***
                        {                                      // ***
                            fabricDB.reset();                  // ***
                            connectionDB.reset();              // ***
                        }                                      // ***
                        if (fabricWinnum)
                        {
                           fabricWinnum.reset();
                        }
                    );                                          // ***
                    
                    
                    
                    {
                        std::unique_ptr<tmk::dbpg::Writer> pWriter(nullptr);
                        switch (dataSenderOptions.mode)
                        {
                            case tp::MODE_MIDDLE_BLOCKDB::MODE_DB_RB :
                                    {
                                        TRACE_N_CONSOLE(INFO, "[datasender_toWinnum_Postgresql]: Hello i'm here !!!");
                                        TRACE_N_CONSOLE(INFO, "[datasender_toWinnum_Postgresql]: object : %s", loadedServerDBSettings.get_type_Object());
                                        connectionDB.reset(new tmk::dbpg::Connection_toDB(loadedServerDBSettings));                                                // ***
                                        fabricDB.reset(new tmk::dbpg::fabricWriterDB(*connectionDB, loadedServerDBSettings ));                                     // ***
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
                        
                        tmk::dbpg::DBWorker_RB dbworker_rb(   dataSenderOptions.mode,
                                                              loadedServerDBSettings,
                                                              (*src_holder)[dataSenderOptions.nameRB],
                                                              maxNumObjects_inQueue, pWriter.get());

                        // std::chrono::milliseconds value_time = 500ms;
                        std::chrono::milliseconds value_time = 500ms;
                        while(neosmart::WaitForEvent(interruptedEvent,10)==WAIT_TIMEOUT)
                        {
                            dbworker_rb.WorkWithObjectNonStatic(value_time.count());
                        }
                    }
                    
                    
                    
                    
                    
                    
                    
                    
                    
                    
                    
                    
                    
TEST(HeadServerTests, resourceRegister) {
    auto config_file{"full_config.json"};
    std::string cmd = std::string{"unused_path/to/exec --config "}+config_file;

    saveJsonConfig(config_file);
        
    auto command_line = parseCommandLine(cmd);

    namespace bi = boost::interprocess;

    fruit::Injector<IHeadServer,
                    IProcessManager,
                    RingBufferManager,
                    CommandsManager,
                    IEventAggregator,
                    ResourceMonitor,
                    ResourceRegister
                   > injector(getHeadServerComponent, command_line.first, command_line.second);
    ResourceRegister* rr(injector);
    tmk::remoting::getAcquireResourceGlobal() = std::bind_front(&ResourceRegister::acquire, rr);
    tmk::remoting::getReleaseResourceGlobal() = std::bind_front(&ResourceRegister::release, rr);
    tmk::remoting::getReleaseAllResourcesGlobal() = std::bind_front(&ResourceRegister::releaseAll, rr);
        
    tmk::remoting::SoAArgs args={ .url = "127.0.0.1",
                        .port = 60001,
                        .concurrency = 1};
    
    bi::named_semaphore::remove("sem1");
    bi::named_semaphore::remove("sem2");

    if (0 == fork()) {
        std::this_thread::sleep_for(std::chrono::milliseconds{100});
        auto client = tmk::remoting::SoA::ConnectToServer(args);
        auto p_remote_interface = client.CreateInterface<tmk::remoting::IRemoteRegister>();
        bi::named_semaphore sm1{bi::open_only, "sem1"};
        bi::named_semaphore sm2{bi::open_only, "sem2"};
        ASSERT_EQ(sm1.timed_wait(boost::posix_time::second_clock::universal_time() + boost::posix_time::seconds(2)), true);
        int value;
        ASSERT_TRUE(p_remote_interface->acquire("rpc_ports_pool", getpid(), value));
        ASSERT_EQ(value, 60004);
        sm2.post(); //acquired a RB
        ASSERT_EQ(sm1.timed_wait(boost::posix_time::second_clock::universal_time() + boost::posix_time::seconds(2)), true);
        ASSERT_TRUE(p_remote_interface->acquire("rpc_ports_pool", getpid(), value));
        // 60002 was freed by the main process
        ASSERT_EQ(value, 60002);
        ASSERT_NO_THROW(p_remote_interface->releaseAll(getpid()));
        sm2.post(); //acquired a RB
        exit(0);
    }    
    auto sm1{bi::named_semaphore{bi::create_only, "sem1", 0}};
    auto sm2{bi::named_semaphore{bi::create_only, "sem2", 0}};

    auto client = tmk::remoting::SoA::ConnectToServer(args);
    auto p_remote_interface = client.CreateInterface<tmk::remoting::IRemoteRegister>();

    int value;
    ASSERT_TRUE(p_remote_interface->acquire("rpc_ports_pool", getpid(), value));
    ASSERT_EQ(value, 60002);
    ASSERT_TRUE(p_remote_interface->acquire("rpc_ports_pool", getpid(), value));
    ASSERT_EQ(value, 60003);
    sm1.post();
    ASSERT_EQ(sm2.timed_wait(boost::posix_time::second_clock::universal_time() + boost::posix_time::seconds(2)), true);
    ASSERT_TRUE(p_remote_interface->acquire("rpc_ports_pool", getpid(), value));
    // 60004 was used by a forked process
    ASSERT_EQ(value, 60005);
    ASSERT_TRUE(p_remote_interface->release("rpc_ports_pool", getpid(), 60002));
    sm1.post();
    ASSERT_EQ(sm2.timed_wait(boost::posix_time::second_clock::universal_time() + boost::posix_time::seconds(2)), true);
    ASSERT_TRUE(p_remote_interface->acquire("rpc_ports_pool", getpid(), value));
    // 60002 and 60004 were freed by the a forked process
    ASSERT_EQ(value, 60002);
    ASSERT_TRUE(p_remote_interface->acquire("rpc_ports_pool", getpid(), value));
    ASSERT_EQ(value, 60004);
    ASSERT_NO_THROW(p_remote_interface->releaseAll(getpid()));
    ASSERT_TRUE(p_remote_interface->acquire("rpc_ports_pool", getpid(), value));
    ASSERT_EQ(value, 60002);

    tmk::remoting::getAcquireResourceGlobal() = {};
    tmk::remoting::getReleaseResourceGlobal() = {};
    tmk::remoting::getReleaseAllResourcesGlobal() = {};

    std::this_thread::sleep_for(std::chrono::milliseconds{1000});
}

                    
                    
                    
                    
                    
                    
                    
                    
                    
                    
                    
                    
