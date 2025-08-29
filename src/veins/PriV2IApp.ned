import veins.modules.application.traci.DemoBaseApplLayer;

simple PriV2IApp extends DemoBaseApplLayer
{
    parameters:
        bool   isRsu                     = default(false);
        double downlinkInterval @unit(s) = default(0.1s);
        int    payloadUplink   @unit(B)  = default(696B);
        int    payloadDownlink @unit(B)  = default(296B);
        double rsuRadius       @unit(m)  = default(300m);

        @signal[delayUplink](type=double);
        @signal[delayDownlink](type=double);
        @signal[delayRoundtrip](type=double);
        @signal[txUplink](type=long);
        @signal[rxUplink](type=long);
        @signal[txDownlink](type=long);
        @signal[rxDownlink](type=long);

        @statistic[DelayRoundtrip](source=delayRoundtrip; record=vector,mean,max);
        @statistic[TxUplink](source=txUplink; record=count);
        @statistic[RxUplink](source=rxUplink; record=count);
        @statistic[TxDownlink](source=txDownlink; record=count);
        @statistic[RxDownlink](source=rxDownlink; record=count);
}

