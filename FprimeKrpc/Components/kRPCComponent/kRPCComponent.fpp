module FprimeKrpc {

    enum SolarPanel {
        SOLAR_PANEL_0 = 0
        SOLAR_PANEL_1 = 1
        SOLAR_PANEL_2 = 2
        SOLAR_PANEL_ALL = 3
    }

    enum SolarPanelAction {
        SOLAR_PANEL_RETRACT = 0
        SOLAR_PANEL_DEPLOY = 1
    }

    @ Manages kRPC connection
    active component kRPCComponent {
        param CONNECTION_NAME: string default ""
        param SERVER_ADDRESS: string default "127.0.0.1"
        param CONNECTION_PORT: U16 default 50000
        param CONNECTION_TIMEOUT: U32 default 0
        param HANDSHAKE_TIMEOUT: U32 default 5
        param STALL_TIMEOUT: U32 default 30

        async command CONNECT()
        async command DISCONNECT()

        async command SOLAR_PANELS(
             panel: SolarPanel
             panelAction: SolarPanelAction
        )

        telemetry ElectricCharge: F32
        telemetry BatteryPercentage: F32

        async input port run: Svc.Sched

        ##############################################################################
        #### Uncomment the following examples to start customizing your component ####
        ##############################################################################

        # @ Example async command
        # async command COMMAND_NAME(param_name: U32)

        # @ Example telemetry counter
        # telemetry ExampleCounter: U64

        # @ Example event
        # event ExampleStateEvent(example_state: Fw.On) severity activity high id 0 format "State set to {}"

        # @ Example port: receiving calls from the rate group
        # sync input port run: Svc.Sched

        # @ Example parameter
        # param PARAMETER_NAME: U32

        ###############################################################################
        # Standard AC Ports: Required for Channels, Events, Commands, and Parameters  #
        ###############################################################################
        @ Port for requesting the current time
        time get port timeCaller

        @ Enables command handling
        import Fw.Command

        @ Enables event handling
        import Fw.Event

        @ Enables telemetry channels handling
        import Fw.Channel

        @ Port to return the value of a parameter
        param get port prmGetOut

        @Port to set the value of a parameter
        param set port prmSetOut

    }
}
