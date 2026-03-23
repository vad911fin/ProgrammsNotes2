pSoa = std::make_unique<tmk::remoting::SoA>(std::move(tmk::remoting::SoA::ConnectToServer(soa_ep)));




ST(soa_test, basic_fabric_test)
{
    rem::SoAArgs args={ .url = "127.0.0.1",
                        .port = 60001,
                        .concurrency = 1};
    EXPECT_NO_THROW(                        
        rem::LocalSoA server(args);
        for(int i=0;i<10;i++)
        {
            rem::SoA client=rem::SoA::ConnectToServer(args);
            obj_handle handle= client.Fabric().CreateObject(__uuidof<rem::ITestInterface>());
            EXPECT_NE(handle,nullptr);
            std::this_thread::sleep_for(100ms);
        }
        
    );
}




TEST(soa_test, full_call_test)
{
    rem::SoAArgs args={ .url = "127.0.0.1",
                        .port = 60001,
                        .concurrency = 1};
    std::ptrdiff_t cnt=0;
    (void)(&GetITestInterfaceDescs);
    EXPECT_NO_THROW(                        
        rem::LocalSoA server(args);
        for(int i=0;i<10;i++)
        {
            rem::SoA client=rem::SoA::ConnectToServer(args);
            rem::ITestInterface* pIface = client.CreateInterface<rem::ITestInterface>();
            (void)pIface;
            for(size_t k=0;k<10;k++)
            {
                try
                {
                    std::string test_msg = fmt::v7::format("test_message_{0}",k);
                    pIface->SendMessage(test_msg);
                    std::string test_message_copy=test_msg;
                    pIface->GetMessage(test_message_copy,k);
                    TRACE_N_CONSOLE(INFO,"before call msg is \"%s\" after msg is \"%s\"",test_msg,test_message_copy);
                    EXPECT_NE(test_msg,test_message_copy);
                }
                catch(const ::rpc::rpc_error& ex)
                {
                    CONSOLE("exception was caught:\n\"%s\"\nfunction name \"%s\"",ex.what(),ex.get_function_name());
                    throw;
                }
                catch(const std::exception& ex)
                {
                    CONSOLE("exception was caught:\n\"%s\"",ex.what());
                    throw;
                }
            }
            std::this_thread::sleep_for(100ms);
        }
    );
    EXPECT_EQ(cnt,0);
}

