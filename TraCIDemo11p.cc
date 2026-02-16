#include "veins/modules/application/traci/TraCIDemo11p.h"
#include "veins/modules/application/traci/TraCIDemo11pMessage_m.h"
#include "veins/modules/mobility/traci/TraCICommandInterface.h"

#include <iostream>

using namespace veins;

Define_Module(veins::TraCIDemo11p);

void TraCIDemo11p::initialize(int stage)
{
    DemoBaseApplLayer::initialize(stage);

    if (stage == 0) {
        sentMessage = false;
        lastDroveAt = simTime();

        // Read weather condition from global parameter
        if (getSimulation()->getSystemModule()->hasPar("weather")) {
            weatherCondition =
                getSimulation()->getSystemModule()->par("weather").stringValue();
        }
        else {
            weatherCondition = "Unknown";
        }
    }
}

void TraCIDemo11p::handleSelfMsg(cMessage* msg)
{
    DemoBaseApplLayer::handleSelfMsg(msg);
}

void TraCIDemo11p::onWSA(DemoServiceAdvertisment* wsa)
{
    // Not used
}

void TraCIDemo11p::onWSM(BaseFrame1609_4* frame)
{
    TraCIDemo11pMessage* wsm = check_and_cast<TraCIDemo11pMessage*>(frame);

    std::cout << "[ACCIDENT WARNING RECEIVED] "
              << "Weather=" << weatherCondition
              << " ReceiverVehicle=" << myId
              << " SenderVehicle=" << wsm->getSenderAddress()
              << " RoadID=" << wsm->getDemoData()
              << " Time=" << simTime()
              << std::endl;

    // OMNeT++ color for receiver vehicle
    findHost()->getDisplayString().setTagArg("i", 1, "yellow");

    // Change route to avoid accident road
    if (mobility->getRoadId()[0] != ':') {
        traciVehicle->changeRoute(wsm->getDemoData(), 9999);
    }
}

void TraCIDemo11p::handlePositionUpdate(cObject* obj)
{
    DemoBaseApplLayer::handlePositionUpdate(obj);

    // Accident detection: vehicle stopped for more than 10 seconds
    if (mobility->getSpeed() < 0.1) {

        if (!sentMessage && (simTime() - lastDroveAt > 10)) {

            sentMessage = true;

            std::cout << "[ACCIDENT DETECTED] "
                      << "Weather=" << weatherCondition
                      << " Vehicle=" << myId
                      << " RoadID=" << mobility->getRoadId()
                      << " Time=" << simTime()
                      << std::endl;

            // 🔴 OMNeT++ node color
            findHost()->getDisplayString().setTagArg("i", 1, "red");

            // 🔴 SUMO vehicle color (RGBA required)
            TraCICommandInterface::Vehicle veh(traci, mobility->getExternalId());
            veh.setColor(TraCIColor(255, 0, 0, 255));  // RED, fully visible
            veh.setSpeed(0);                          // Stop vehicle

            // Broadcast accident warning
            TraCIDemo11pMessage* wsm = new TraCIDemo11pMessage();
            populateWSM(wsm);
            wsm->setDemoData(mobility->getRoadId().c_str());
            sendDown(wsm);
        }
    }
    else {
        lastDroveAt = simTime();
    }
}
