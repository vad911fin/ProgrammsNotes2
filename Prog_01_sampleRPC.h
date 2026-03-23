#ifndef INFRASTRUCTURE_CHANNELMANAGER_REMOTECHANNELMANAGER
#define INFRASTRUCTURE_CHANNELMANAGER_REMOTECHANNELMANAGER

#include <libremoting/CoClassRegistration.h>
#include <libremoting/IfacesDeclarations.h>
#include <libremoting/RegistrationImpl.h>
#include <libremoting/CustomPackers.h>
#include <detail/SoA_fabrics.h>
#include <log/trace.h>

#include <string>
#include <functional>

namespace tmk::remoting {

using ChannelResultInt = int;
enum class RegisterChannelResult : ChannelResultInt
{
    ALLOCATED,
    REALLOCATED,
    EXISTS,
    FAILED
};

enum class UnregisterChannelResult : ChannelResultInt
{
    DEALLOCATED,
    DEALLOCATED_FORCEFULLY,
    USERS_REMAIN,
    NOT_EXISTING,
    FAILED
};

using RegisterChannelF = std::function<RegisterChannelResult(std::string, pid_t, bool, std::string&)>;
using UnregisterChannelF = std::function<UnregisterChannelResult(std::string, pid_t, bool)>;

RegisterChannelF& getRegisterChannelGlobal();
UnregisterChannelF& getUnregisterChannelGlobal();

DEFINE_REMOTING_INTERFACE(IRemoteChannelManager,"c0b4125b-f759-4b12-80bd-d58d856c91e0")
{
    virtual RegisterChannelResult registerChannel(std::string name, pid_t pid, bool reallocate, std::string &out_segment_name) = 0;
    virtual UnregisterChannelResult unregisterChannel(std::string name, pid_t pid, bool force) = 0; 
};

BOOST_DESCRIBE_STRUCT(IRemoteChannelManager,(),(registerChannel, unregisterChannel))

DECLARE_COCLASS(RemoteChannelManagerImpl,tmk::remoting::IRemoteChannelManager)
{
public:
    RegisterChannelResult registerChannel(std::string name, pid_t pid, bool reallocate, std::string &out_segment_name) override;
    UnregisterChannelResult unregisterChannel(std::string name, pid_t pid, bool force) override;
private:
    
};
}

#endif // INFRASTRUCTURE_CHANNELMANAGER_REMOTECHANNELMANAGER
