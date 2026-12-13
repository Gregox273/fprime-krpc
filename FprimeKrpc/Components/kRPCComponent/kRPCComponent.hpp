// ======================================================================
// \title  kRPCComponent.hpp
// \author greg
// \brief  hpp file for kRPCComponent component implementation class
// ======================================================================

#ifndef FprimeKrpc_kRPCComponent_HPP
#define FprimeKrpc_kRPCComponent_HPP

#include <memory>
#include "FprimeKrpc/Components/kRPCComponent/kRPCComponentComponentAc.hpp"

namespace FprimeKrpc {

class KrpcHandle;

class kRPCComponent final : public kRPCComponentComponentBase {
  public:
    // ----------------------------------------------------------------------
    // Component construction and destruction
    // ----------------------------------------------------------------------

    //! Construct kRPCComponent object
    kRPCComponent(const char* const compName  //!< The component name
    );

    //! Destroy kRPCComponent object
    ~kRPCComponent();

  private:
    std::unique_ptr<KrpcHandle> krpcHandle;

  private:
    // ----------------------------------------------------------------------
    // Handler implementations for typed input ports
    // ----------------------------------------------------------------------

    //! Handler implementation for run
    void run_handler(FwIndexType portNum,  //!< The port number
                     U32 context           //!< The call order
                     ) override;

  private:
    // ----------------------------------------------------------------------
    // Handler implementations for commands
    // ----------------------------------------------------------------------

    //! Handler implementation for command CONNECT
    void CONNECT_cmdHandler(FwOpcodeType opCode,  //!< The opcode
                            U32 cmdSeq            //!< The command sequence number
                            ) override;

    //! Handler implementation for command DISCONNECT
    void DISCONNECT_cmdHandler(FwOpcodeType opCode,  //!< The opcode
                               U32 cmdSeq            //!< The command sequence number
                               ) override;

    //! Handler implementation for command SOLAR_PANELS
    void SOLAR_PANELS_cmdHandler(FwOpcodeType opCode,  //!< The opcode
                                 U32 cmdSeq,           //!< The command sequence number
                                 const FprimeKrpc::SolarPanel& panel,
                                 const FprimeKrpc::SolarPanelAction& panelAction) override;
};

}  // namespace FprimeKrpc

#endif
