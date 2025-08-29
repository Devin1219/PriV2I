#include "veins/modules/application/traci/DemoBaseApplLayer.h"
#include "veins/modules/messages/WaveShortMessage_m.h"
#include "veins/modules/utility/Consts80211p.h"
#include "veins/modules/utility/TraCIScenarioManager.h"
#include "veins/modules/utility/TraCIScenarioManagerAccess.h"
#include "veins/modules/mobility/traci/TraCIMobility.h"
#include "veins/base/utils/Coord.h"
#include <unordered_set>
#include <unordered_map>
#include <cstring>

using namespace veins;

class PriV2IApp : public DemoBaseApplLayer {
  protected:
    cMessage* downlinkTimer = nullptr;
    bool isRsu = false;
    simtime_t downlinkInterval;
    int payloadUplink = 696;
    int payloadDownlink = 296;
    bool uplinkOnceSent = false;
    int lastRsuAddr = -1;
    std::unordered_set<int> unicastedCars;
    std::unordered_map<int, simtime_t> tDownSent;
    simsignal_t sigDelayUplink;
    simsignal_t sigDelayDownlink;
    simsignal_t sigDelayRoundtrip;
    simsignal_t sigTxUplink;
    simsignal_t sigRxUplink;
    simsignal_t sigTxDownlink;
    simsignal_t sigRxDownlink;
    long txUpCnt = 0, rxUpCnt = 0, txDnCnt = 0, rxDnCnt = 0;
    double rsuRadius = 300.0;

  protected:
    virtual void initialize(int stage) override {
        DemoBaseApplLayer::initialize(stage);
        if (stage == 0) {
            isRsu = par("isRsu").boolValue();
            downlinkInterval = par("downlinkInterval");
            payloadUplink   = par("payloadUplink").intValue();
            payloadDownlink = par("payloadDownlink").intValue();
            if (hasPar("rsuRadius")) rsuRadius = par("rsuRadius").doubleValue();
            downlinkTimer = new cMessage("downlinkTimer");
            sigDelayUplink = registerSignal("delayUplink");
            sigDelayDownlink = registerSignal("delayDownlink");
            sigDelayRoundtrip = registerSignal("delayRoundtrip");
            sigTxUplink = registerSignal("txUplink");
            sigRxUplink = registerSignal("rxUplink");
            sigTxDownlink = registerSignal("txDownlink");
            sigRxDownlink = registerSignal("rxDownlink");
            if (isRsu && downlinkInterval > SIMTIME_ZERO) {
                scheduleAt(simTime() + uniform(0, downlinkInterval.dbl()), downlinkTimer);
            }
        }
    }

    virtual void finish() override {
        recordScalar("txUplink.count", txUpCnt);
        recordScalar("rxUplink.count", rxUpCnt);
        recordScalar("txDownlink.count", txDnCnt);
        recordScalar("rxDownlink.count", rxDnCnt);
        if (isRsu) {
            double expected = static_cast<double>(txDnCnt);
            double got = static_cast<double>(rxUpCnt);
            double pdr = expected > 0 ? (got / expected) : 0.0;
            double loss = expected > 0 ? ((expected - got) / expected) : 0.0;
            recordScalar("roundtrip.pdr", pdr);
            recordScalar("roundtrip.loss", loss);
        }
        cancelAndDelete(downlinkTimer);
        DemoBaseApplLayer::finish();
    }

    virtual void handleSelfMsg(cMessage* msg) override {
        if (msg == downlinkTimer) {
            unicastDownlinkOncePerVehicleWithRadius();
            scheduleAt(simTime() + downlinkInterval, downlinkTimer);
        }
        else {
            DemoBaseApplLayer::handleSelfMsg(msg);
        }
    }

    Coord rsuPosition() {
        Coord c(0,0,0);
        cModule* mob = getParentModule()->getSubmodule("mobility");
        if (mob) {
            if (mob->hasPar("x")) c.x = mob->par("x").doubleValue();
            if (mob->hasPar("y")) c.y = mob->par("y").doubleValue();
            if (mob->hasPar("z")) c.z = mob->par("z").doubleValue();
        }
        return c;
    }

    void unicastDownlinkOncePerVehicleWithRadius() {
        auto* mgr = TraCIScenarioManagerAccess().get();
        if (!mgr) return;
        Coord rpos = rsuPosition();
        const auto& hosts = mgr->getManagedHosts();
        for (const auto& kv : hosts) {
            cModule* car = kv.second;
            if (!car) continue;
            if (strcmp(car->getName(), "node") != 0) continue;
            auto* mob = dynamic_cast<TraCIMobility*>(car->getSubmodule("veinsmobility"));
            if (!mob) continue;
            Coord cpos = mob->getCurrentPosition();
            if (rpos.distance(cpos) > rsuRadius) continue;
            int carAddr = car->getId();
            if (unicastedCars.find(carAddr) != unicastedCars.end()) continue;
            auto* wsm = new WaveShortMessage();
            wsm->setWsmVersion(1);
            wsm->setRecipientAddress(carAddr);
            wsm->setSenderAddress(myId);
            wsm->setSerial(0);
            wsm->setPsid(0);
            wsm->setChannelNumber(Channels::CCH);
            wsm->setPriority(3);
            wsm->setTimestamp(simTime());
            wsm->setByteLength(payloadDownlink);
            emit(sigTxDownlink, 1);
            txDnCnt++;
            sendWSM(wsm);
            unicastedCars.insert(carAddr);
            tDownSent[carAddr] = simTime();
        }
    }

    void sendUplinkUnicastToRsu(int rsuAddr) {
        auto* wsm = new WaveShortMessage();
        wsm->setWsmVersion(1);
        wsm->setRecipientAddress(rsuAddr);
        wsm->setSenderAddress(myId);
        wsm->setSerial(0);
        wsm->setPsid(0);
        wsm->setChannelNumber(Channels::CCH);
        wsm->setPriority(3);
        wsm->setTimestamp(simTime());
        wsm->setByteLength(payloadUplink);
        emit(sigTxUplink, 1);
        txUpCnt++;
        sendWSM(wsm);
    }

    virtual void onWSM(WaveShortMessage* wsm) override {
        simtime_t d = simTime() - wsm->getTimestamp();
        if (isRsu) {
            emit(sigDelayUplink, d.dbl());
            emit(sigRxUplink, 1);
            rxUpCnt++;
            int carAddr = wsm->getSenderAddress();
            auto it = tDownSent.find(carAddr);
            if (it != tDownSent.end()) {
                simtime_t roundtrip = simTime() - it->second;
                emit(sigDelayRoundtrip, roundtrip.dbl());
            }
        }
        else {
            emit(sigDelayDownlink, d.dbl());
            emit(sigRxDownlink, 1);
            rxDnCnt++;
            if (!uplinkOnceSent) {
                lastRsuAddr = wsm->getSenderAddress();
                sendUplinkUnicastToRsu(lastRsuAddr);
                uplinkOnceSent = true;
            }
        }
        delete wsm;
    }
};

Define_Module(PriV2IApp);

