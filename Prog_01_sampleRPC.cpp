#include <libinfrastructure/channel_manager/RemoteChannelManager.h>

namespace tmk::remoting {

RegisterChannelF& getRegisterChannelGlobal() {
    static RegisterChannelF registerChannelGlobal = {};
    return registerChannelGlobal;
}

UnregisterChannelF& getUnregisterChannelGlobal() {
    static UnregisterChannelF unregisterChannelGlobal = {};
    return unregisterChannelGlobal;
}

RegisterChannelResult RemoteChannelManagerImpl::registerChannel(std::string name, pid_t pid, bool reallocate, std::string &out_segment_name){
    if (!getRegisterChannelGlobal()) {
        TRACE(ERROR, "Failed to register a channel, registerChannelGlobal is not initialized");
        return RegisterChannelResult::FAILED;
    }
    return getRegisterChannelGlobal()(name, pid, reallocate, out_segment_name);
}

UnregisterChannelResult RemoteChannelManagerImpl::unregisterChannel(std::string name, pid_t pid, bool force){
    if (!getUnregisterChannelGlobal()) {
        TRACE(ERROR, "Failed to unregister the channel, unregisterChannelGlobal is not initialized");
        return UnregisterChannelResult::FAILED;
    }
    return getUnregisterChannelGlobal()(name, pid, force);
}

}
