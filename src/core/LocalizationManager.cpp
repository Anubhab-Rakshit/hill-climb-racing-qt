#include "LocalizationManager.h"
#include <algorithm>

namespace Core {

LocalizationManager& LocalizationManager::instance() {
    static LocalizationManager s_instance;
    return s_instance;
}

LocalizationManager::LocalizationManager()
    : m_language(Language::ENGLISH)
{
}

std::string LocalizationManager::getStageName(const std::string& stageId) const {
    if (m_language == Language::ENGLISH) {
        if (stageId == "countryside") return "COUNTRYSIDE";
        if (stageId == "desert") return "DESERT";
        if (stageId == "mountain") return "MOUNTAIN";
        if (stageId == "moon") return "MOON";
        if (stageId == "volcano") return "VOLCANO";
        if (stageId == "highway" || stageId == "neon") return "NEON HIGHWAY";
        if (stageId == "lanka") return "GOLDEN LANKA";
        return stageId;
    }

    // Bengali Mode (বাংলা মোড)
    if (stageId == "countryside") return "GOVINDAPUR";
    if (stageId == "desert") return "THAR MARUBHUMI";
    if (stageId == "mountain") return "DARJEELING";
    if (stageId == "moon") return "CHANDRAJAAN";
    if (stageId == "volcano") return "AGNIGIRI";
    if (stageId == "highway" || stageId == "neon") return "JHIKIMIKI";
    if (stageId == "lanka") return "SWARNA LANKA";
    return stageId;
}

std::string LocalizationManager::getStageTagline(const std::string& stageId) const {
    if (m_language == Language::ENGLISH) {
        if (stageId == "countryside") return "Rolling emerald hills & pastoral tranquility";
        if (stageId == "desert") return "Arid dunes with high friction & shifting sands";
        if (stageId == "mountain") return "Steep 45-degree rock faces & bouncy ledges";
        if (stageId == "moon") return "Extreme low gravity with mammoth crater jumps";
        if (stageId == "volcano") return "Smoldering basalt peaks & erupting magma vents";
        if (stageId == "highway" || stageId == "neon") return "Low-gravity high-grip cyber grid with spikes & thunder";
        return "Classic rally circuit";
    }

    // Bengali Mode
    if (stageId == "countryside") return "Kancha rasta aar dhaan khet - jhakuni khete khete cholo!";
    if (stageId == "desert") return "Balir choray tyre grip besi, sabdhane handle ghoran!";
    if (stageId == "mountain") return "Khara paharer banke banke kuasha aar bouncy pathor!";
    if (stageId == "moon") return "Kom madhyakarshone chander deshe lamba lamba laaf!";
    if (stageId == "volcano") return "Lavar upor drive, jwalonto agun theke sabdhan!";
    if (stageId == "highway" || stageId == "neon") return "Cyber raat aar neon aloy bajro o kantar bhora poth!";
    return "Khapchhada circuit!";
}

std::string LocalizationManager::getVehicleName(int vehicleType) const {
    if (m_language == Language::ENGLISH) {
        switch (vehicleType) {
            case 0:  return "OFFROADER";
            case 1:  return "RALLY CAR";
            case 2:  return "SPORTS COUPE";
            case 3:  return "SUPERCAR";
            case 4:  return "PICKUP TRUCK";
            case 5:  return "MONSTER TRUCK";
            case 6:  return "DESERT RAID";
            case 7:  return "FORMULA RACER";
            case 8:  return "MUSCLE CAR";
            case 9:  return "ELECTRIC OFFROADER";
            case 10: return "MOTOCROSS BIKE";
            case 11: return "QUAD BIKE";
            default: return "RACER RIG";
        }
    }

    // Bengali Mode
    switch (vehicleType) {
        case 0:  return "JONGOL JEEP (OFFROADER)";
        case 1:  return "TOOFAN RALLY CAR";
        case 2:  return "SHOHOREY COUPE";
        case 3:  return "BIJLI SUPERCAR";
        case 4:  return "MALBAHI PICKUP";
        case 5:  return "GUNDA MONSTER TRUCK";
        case 6:  return "BALU JHOR RAID";
        case 7:  return "ROCKET FORMULA";
        case 8:  return "LOHAR MUSCLE CAR";
        case 9:  return "BIDYUT OFFROADER";
        case 10: return "PHATPHATI (DIRT BIKE)";
        case 11: return "CHAAR CHAKAR GHODA (QUAD)";
        default: return "DESHI GAARI";
    }
}

std::string LocalizationManager::getVehicleTagline(int vehicleType) const {
    if (m_language == Language::ENGLISH) {
        switch (vehicleType) {
            case 0:  return "Classic reliable 4x4 offroad jeep";
            case 1:  return "High-RPM turbo rally car with crisp balance";
            case 2:  return "Nimble rear-drive sports coupe built for crests";
            case 3:  return "Twin-turbo hypercar with blistering top speed";
            case 4:  return "Workhorse diesel truck with sturdy leaf suspension";
            case 5:  return "Heavy behemoth with gargantuan monster tyres";
            case 6:  return "Long-wheelbase dune raid runner for rough tracks";
            case 7:  return "Ground-effect aero missile built for extreme velocity";
            case 8:  return "Raw V8 retro muscle machine with punchy torque";
            case 9:  return "Silent dual-motor instant-torque electric climber";
            case 10: return "Ultra-light agile dirtbike with fast airtime rotation";
            case 11: return "All-terrain 4WD quad bike with balanced stability";
            default: return "Custom racing machine";
        }
    }

    // Bengali Mode
    switch (vehicleType) {
        case 0:  return "Sadharon kintu bhorosha joggo 4x4 jeep";
        case 1:  return "Dhoom machano speed aar rally balance!";
        case 2:  return "Chhoto kintu rastay urey berano sports car";
        case 3:  return "Jhorer moto chhutbe ei supercar!";
        case 4:  return "Bojhai pickup gari, dheere kintu pother raja!";
        case 5:  return "Bishaal chakaar gunda gari, sob guro kore debe!";
        case 6:  return "Morubhumir balite chhote beporowa vabe!";
        case 7:  return "Rocket er moto chhutbe formula gari!";
        case 8:  return "Dumdum awaj aar bhari engine er muscle gari";
        case 9:  return "Bidyut shaktir nishobdo hill-climber!";
        case 10: return "Halka phatphati, haway ultano khub shohoj!";
        case 11: return "Chaar chakar ghoda, sob rastay daurabe!";
        default: return "Ajob deshi gaari!";
    }
}

std::string LocalizationManager::getStuntTitle(const std::string& stuntKey) const {
    if (m_language == Language::ENGLISH) return stuntKey;

    // Bengali Mode
    if (stuntKey.find("AIR TIME") != std::string::npos || stuntKey.find("Air Time") != std::string::npos) {
        return "HAWAY URA!";
    }
    if (stuntKey.find("BACKFLIP") != std::string::npos || stuntKey.find("Backflip") != std::string::npos) {
        return "ULTO POLTI (+1000)";
    }
    if (stuntKey.find("FRONTFLIP") != std::string::npos || stuntKey.find("Frontflip") != std::string::npos) {
        return "SAMNE POLTI (+1000)";
    }
    if (stuntKey.find("WHEELIE") != std::string::npos || stuntKey.find("Wheelie") != std::string::npos) {
        return "EK CHAKAY NACH!";
    }
    if (stuntKey.find("CHECKPOINT") != std::string::npos || stuntKey.find("Checkpoint") != std::string::npos) {
        return "PORBO PAAR!";
    }
    if (stuntKey.find("FINISH") != std::string::npos) {
        return "JAI HIND! FINISH!";
    }
    return stuntKey;
}

std::string LocalizationManager::getUIString(const std::string& key) const {
    if (m_language == Language::ENGLISH) {
        if (key == "GAS") return "GAS";
        if (key == "BRAKE") return "BRAKE";
        if (key == "GAME_OVER") return "GAME OVER";
        if (key == "OUT_OF_FUEL") return "OUT OF FUEL!";
        if (key == "DRIVER_DOWN") return "DRIVER DOWN (NECK SNAP)!";
        if (key == "VIP_EVALUATOR") return "VIP EVALUATOR MODE";
        if (key == "DEV_MODE") return "DEVELOPER CONSOLE";
        if (key == "GRAND_PRIX") return "GRAND PRIX CHALLENGE";
        if (key == "GARAGE") return "GARAGE & TUNING";
        if (key == "STAGE_SELECT") return "STAGE SELECT";
        if (key == "COINS") return "COINS";
        if (key == "SPEED") return "SPEED";
        if (key == "DISTANCE") return "DISTANCE";
        return key;
    }

    // Bengali Mode
    if (key == "GAS") return "CHALAO!";
    if (key == "BRAKE") return "THAMO!";
    if (key == "GAME_OVER") return "GARI DHOBA! KHELA SHESH";
    if (key == "OUT_OF_FUEL") return "TEL SHESH! GARI BONDHO";
    if (key == "DRIVER_DOWN") return "GHAR MOTKE GECHE! (CRASH)";
    if (key == "VIP_EVALUATOR") return "PROFESSOR BABUR PASS";
    if (key == "DEV_MODE") return "ENGINEER BABUR CONSOLE";
    if (key == "GRAND_PRIX") return "SERADER LORAI (CHAMPION)";
    if (key == "GARAGE") return "GARIR KARKHANA";
    if (key == "STAGE_SELECT") return "POHTH BACHHO";
    if (key == "COINS") return "POYSA";
    if (key == "SPEED") return "GATI";
    if (key == "DISTANCE") return "DUROTTO";
    return key;
}

} // namespace Core
