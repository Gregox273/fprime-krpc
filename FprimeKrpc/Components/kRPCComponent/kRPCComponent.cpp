// ======================================================================
// \title  kRPCComponent.cpp
// \author greg
// \brief  cpp file for kRPCComponent component implementation class
// ======================================================================

#include "FprimeKrpc/Components/kRPCComponent/kRPCComponent.hpp"
#include <Fw/Prm/ParamValid.hpp>
#include <krpc.hpp>
#include <krpc/function_stream.hpp>
#include <krpc/services/krpc.hpp>
#include <krpc/services/space_center.hpp>

namespace FprimeKrpc {

struct KrpcHandle {
    krpc::Connection conn;
    krpc::Stream<float> ecStream;
    krpc::Stream<float> ecCapacityStream;

    KrpcHandle() : conn(krpc::connect()) { init(); }

    KrpcHandle(const std::string& name,
               const std::string& address,
               unsigned int port,
               std::chrono::milliseconds timeout,
               std::chrono::seconds handshake_timeout,
               std::chrono::seconds stall_timeout)
        : conn(krpc::connect(name, address, port, timeout, handshake_timeout, stall_timeout)) {
        init();
    }

    void init() {
        krpc::services::SpaceCenter space_center(this->conn);
        auto vessel = space_center.active_vessel().value();
        auto resources = vessel.resources();

        this->ecCapacityStream = resources.max_stream("ElectricCharge");
        this->ecCapacityStream.set_rate(1);

        this->ecStream = resources.amount_stream("ElectricCharge");
        this->ecStream.set_rate(1);
    }
};

// ----------------------------------------------------------------------
// Component construction and destruction
// ----------------------------------------------------------------------

kRPCComponent ::kRPCComponent(const char* const compName) : kRPCComponentComponentBase(compName) {}

kRPCComponent ::~kRPCComponent() {}

// ----------------------------------------------------------------------
// Handler implementations for typed input ports
// ----------------------------------------------------------------------

void kRPCComponent ::run_handler(FwIndexType portNum, U32 context) {
    if (!this->krpcHandle) {
        return;
    }
    try {
        const float charge = this->krpcHandle->ecStream();
        const float maxCharge = this->krpcHandle->ecCapacityStream();
        float ecPercent = 0.0f;
        /* Don't divide by zero */
        if (maxCharge != 0.0f) {
            ecPercent = 100.0f * charge / maxCharge;
        }
        this->tlmWrite_ElectricCharge(charge);
        this->tlmWrite_BatteryPercentage(ecPercent);
    } catch (krpc::ConnectionError) {
        this->krpcHandle.reset();
        // TODO: "connection dropped" event
    }
}

// ----------------------------------------------------------------------
// Handler implementations for commands
// ----------------------------------------------------------------------

void kRPCComponent ::CONNECT_cmdHandler(FwOpcodeType opCode, U32 cmdSeq) {
    // Fetch parameters
    Fw::ParamValid valid;

    Fw::String connectionName = this->paramGet_CONNECTION_NAME(valid);
    bool paramsValid = FW_PARAM_OK(valid);

    Fw::String serverAddress = this->paramGet_SERVER_ADDRESS(valid);
    paramsValid &= FW_PARAM_OK(valid);

    U16 connectionPort = this->paramGet_CONNECTION_PORT(valid);
    paramsValid &= FW_PARAM_OK(valid);

    U32 connectionTimeout = this->paramGet_CONNECTION_TIMEOUT(valid);
    paramsValid &= FW_PARAM_OK(valid);

    U32 handshakeTimeout = this->paramGet_HANDSHAKE_TIMEOUT(valid);
    paramsValid &= FW_PARAM_OK(valid);

    U32 stallTimeout = this->paramGet_STALL_TIMEOUT(valid);
    paramsValid &= FW_PARAM_OK(valid);

    try {
        if (paramsValid) {
            this->krpcHandle = std::make_unique<KrpcHandle>(
                connectionName.toChar(), serverAddress.toChar(), connectionPort,
                std::chrono::milliseconds(connectionTimeout), std::chrono::seconds(handshakeTimeout),
                std::chrono::seconds(stallTimeout));
        } else {
            /* Use defaults */
            this->krpcHandle = std::make_unique<KrpcHandle>();
        }

        this->cmdResponse_out(opCode, cmdSeq, Fw::CmdResponse::OK);
    } catch (const std::exception& e) {
        this->cmdResponse_out(opCode, cmdSeq, Fw::CmdResponse::EXECUTION_ERROR);
    }
}

void kRPCComponent ::DISCONNECT_cmdHandler(FwOpcodeType opCode, U32 cmdSeq) {
    if (this->krpcHandle) {
        this->krpcHandle.reset();
    }
    this->cmdResponse_out(opCode, cmdSeq, Fw::CmdResponse::OK);
}

void kRPCComponent ::SOLAR_PANELS_cmdHandler(FwOpcodeType opCode,
                                             U32 cmdSeq,
                                             const FprimeKrpc::SolarPanel& panel,
                                             const FprimeKrpc::SolarPanelAction& panelAction) {
    if (!this->krpcHandle) {
        this->cmdResponse_out(opCode, cmdSeq, Fw::CmdResponse::EXECUTION_ERROR);
        return;
    }

    const bool deployNRetract = (panelAction.e == FprimeKrpc::SolarPanelAction::SOLAR_PANEL_DEPLOY);

    try {
        krpc::services::SpaceCenter space_center(this->krpcHandle->conn);
        auto vessel = space_center.active_vessel().value();
        std::vector<krpc::services::SpaceCenter::SolarPanel> panels = vessel.parts().solar_panels();

        if (panel.e == FprimeKrpc::SolarPanel::SOLAR_PANEL_ALL) {
            for (auto& p : panels) {
                if (p.deployable()) {
                    p.set_deployed(deployNRetract);
                }
            }
        } else {
            try {
                auto& p = panels.at(panel.e);
                if (p.deployable()) {
                    p.set_deployed(deployNRetract);
                }
            } catch (std::out_of_range& e) {
                /* Invalid index */
                this->cmdResponse_out(opCode, cmdSeq, Fw::CmdResponse::EXECUTION_ERROR);
                return;
            }
        }
    } catch (krpc::ConnectionError& e) {
        this->krpcHandle.reset();
        // TODO: "connection dropped" event
        this->cmdResponse_out(opCode, cmdSeq, Fw::CmdResponse::EXECUTION_ERROR);
        return;
    }

    this->cmdResponse_out(opCode, cmdSeq, Fw::CmdResponse::OK);
}

}  // namespace FprimeKrpc
