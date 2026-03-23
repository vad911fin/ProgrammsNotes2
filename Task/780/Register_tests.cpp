#include <gtest/gtest.h>

#include <libcommon/configurator.h>
#include <libcommon/ServerSettings.h>
#include <libcommon/ResourceRegisterSettings.h>
#include <libinfrastructure/register/ResourceRegister.h>

#include <boost/interprocess/managed_shared_memory.hpp>
#include <boost/interprocess/sync/named_semaphore.hpp>
#include <boost/interprocess/ipc/message_queue.hpp>
#include <boost/date_time/posix_time/posix_time.hpp>
#include <nlohmann/json.hpp>

#include <vector>
#include <fstream>
#include <filesystem>
#include <optional>

using Configuration = tmk::common::configuration::Configuration;

void saveJsonConfig(const std::string &file_name) {
    using namespace tmk::common::configuration;

    ServerSettings server_settings("127.0.0.1",
                                   4444,
                                   "127.0.0.1",
                                   60001,
                                   1,
                                   20,
                                   "SHMEM_DATA_NAME",
                                   2000000000,
                                   "BOOST_SEGMENT_NAME",
                                   2000000000);


    ResourceRegisterSettings resource_register_settings({ResourceRegisterSettingsResource{"rpc_ports_pool1", 60002, 60100, true},
                                                         ResourceRegisterSettingsResource{"rpc_ports_pool2", 60101, 60104, false}});
        
    auto config = Configuration(std::make_tuple(server_settings,
                                                resource_register_settings));
    config.Save(file_name);

    CONSOLE("Config saved");
}

TEST(RegisterTests, test1) {
    auto config_file{std::string(std::filesystem::current_path() / "full_config.json")};
    saveJsonConfig(config_file);
    
    Configuration::Reset();
    auto &configuration = Configuration::Load(config_file);
    CONSOLE("Configuration parsed");
            
    tmk::infrastructure::resource_register::ResourceRegister resource_register(configuration, nullptr, nullptr);
    
    std::optional<tmk::infrastructure::resource_register::ResourceRegister::ResourceValue> value;

    value = resource_register.acquire("notexisting resource", "service_1", getpid());
    ASSERT_FALSE(value);
    value = resource_register.acquire("rpc_ports_pool1", "service_1", getpid());
    ASSERT_TRUE(value);
    ASSERT_EQ(*value, 60002);
    value = resource_register.acquire("rpc_ports_pool1", "service_2", getpid());
    ASSERT_TRUE(value);
    ASSERT_EQ(*value, 60003);
    
    ASSERT_TRUE(resource_register.release("service_1", getpid())); //60002

    value = resource_register.acquire("rpc_ports_pool1", "service_1", getpid());
    ASSERT_TRUE(value);
    // 60002 reused
    ASSERT_EQ(*value, 60002);
    // 60010 doesn't belong to current pid
    ASSERT_FALSE(resource_register.release("service_unexisting", getpid()));

    // second resource
    value = resource_register.acquire("rpc_ports_pool2", "service_3", getpid());
    ASSERT_TRUE(value);
    ASSERT_EQ(*value, 60101);
    value = resource_register.acquire("rpc_ports_pool2", "service_4", getpid());
    ASSERT_TRUE(value);
    ASSERT_EQ(*value, 60102);
    value = resource_register.getById("service_3");
    ASSERT_TRUE(value);
    ASSERT_EQ(*value, 60101);
    value = resource_register.acquire("rpc_ports_pool2", "service_5", getpid());
    ASSERT_TRUE(value);
    ASSERT_EQ(*value, 60103);

    ASSERT_TRUE(resource_register.release("service_3", getpid())); //60101
    
    value = resource_register.acquire("rpc_ports_pool2", "service_6", getpid());
    ASSERT_TRUE(value);
    // this resource doesn't reuse
    ASSERT_EQ(*value, 60104);
    // resource is exhausted
    value = resource_register.acquire("rpc_ports_pool2", "service_7", getpid());
    ASSERT_FALSE(value);

    std::this_thread::sleep_for(std::chrono::milliseconds{1000});
}

