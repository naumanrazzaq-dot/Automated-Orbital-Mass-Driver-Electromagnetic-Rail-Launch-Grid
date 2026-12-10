#include <iostream>
#include <string>
#include <iomanip>
#include <exception>

using namespace std;

class RailArcFlashException : public exception {
private:
    string faultAlert;

public:
    RailArcFlashException(string alert) : faultAlert(alert) {}

    const char* what() const noexcept override {
        return faultAlert.c_str();
    }
};

template <typename T>
class AccelerationProfile {
private:
    T gForceSamples[3];
    int count;

public:
    AccelerationProfile() : count(0) {}

    void logGForce(T val) {
        if (count < 3) {
            gForceSamples[count++] = val;
        }
    }

    T getPeakGForce() const {
        if (count == 0) {
            return 0;
        }
        T peak = gForceSamples[0];
        for (int i = 1; i < count; i++) {
            if (gForceSamples[i] > peak) {
                peak = gForceSamples[i];
            }
        }
        return peak;
    }
};

class LaunchControlBunker {
private:
    string bunkerID;
    double elevationMeters;

public:
    LaunchControlBunker(string id, double elevation) : bunkerID(id), elevationMeters(elevation) {}

    void reportCommandSync() const {
        cout << "Launch sequence authorized by Bunker [" << bunkerID << "] at "
             << fixed << setprecision(0) << elevationMeters << " m altitude." << endl;
    }
};

class CapacitorBankArray {
private:
    double chargeVoltageKV;

public:
    CapacitorBankArray(double voltage) : chargeVoltageKV(voltage) {}

    void verifyCapacitorCharge() const {
        if (chargeVoltageKV < 45.0) {
            throw RailArcFlashException("UNDER-VOLTAGE FAULT: Pulsed capacitor bank below 45 kV launch threshold.");
        }
        cout << "Pulsed-power capacitor bank charged to " << fixed << setprecision(1)
             << chargeVoltageKV << " kV." << endl;
    }
};

class MassDriverTrack {
protected:
    string trackID;
    bool railsEnergized;

public:
    static int activeTracks;

    MassDriverTrack(string id) : trackID(id), railsEnergized(true) {
        activeTracks++;
    }

    virtual ~MassDriverTrack() {
        activeTracks--;
    }

    virtual void executeLaunchSequence() = 0;

    friend class BallisticSafetyOfficer;

    friend ostream& operator<<(ostream& out, const MassDriverTrack& track) {
        out << "[Mass-Driver: " << track.trackID << " | Rails: " << (track.railsEnergized ? "CHARGED" : "GROUNDED") << "]";
        return out;
    }
};

int MassDriverTrack::activeTracks = 0;

class CoilgunStatorModule : virtual public MassDriverTrack {
protected:
    double muzzleVelocityKmSec;

public:
    CoilgunStatorModule(string id, double velocity) : MassDriverTrack(id), muzzleVelocityKmSec(velocity) {}

    void checkElectromagneticStages() {
        cout << "Linear coilgun stages [" << trackID << "] exit velocity: " << muzzleVelocityKmSec << " km/s." << endl;
    }
};

class PlasmaArmatureModule : virtual public MassDriverTrack {
protected:
    double railTempKelvin;

public:
    PlasmaArmatureModule(string id, double temp) : MassDriverTrack(id), railTempKelvin(temp) {}

    void monitorRailAblation() {
        if (railTempKelvin > 1800.0) {
            throw RailArcFlashException("RAIL ABLATION ALERT: Copper-tungsten rails exceeded 1800 K thermal limit.");
        }
        cout << "Guideway rail sensors [" << trackID << "] peak temperature: " << railTempKelvin << " K." << endl;
    }
};

class ElectromagneticLauncher : public CoilgunStatorModule, public PlasmaArmatureModule {
private:
    CapacitorBankArray powerBank;
    LaunchControlBunker* commandBunker;
    AccelerationProfile<double> gLoadLog;
    double payloadMassKg;

public:
    ElectromagneticLauncher(string id, double velocity, double railTemp, double voltageKV, LaunchControlBunker* bunker, double massKg)
        : MassDriverTrack(id),
          CoilgunStatorModule(id, velocity),
          PlasmaArmatureModule(id, railTemp),
          powerBank(voltageKV),
          commandBunker(bunker),
          payloadMassKg(massKg) {
        gLoadLog.logGForce(18.5);
        gLoadLog.logGForce(24.2);
        gLoadLog.logGForce(21.0);
    }

    ~ElectromagneticLauncher() {
        cout << "Track " << trackID << " capacitor banks bled and muzzle vacuum door sealed." << endl;
    }

    double operator+(const ElectromagneticLauncher& other) const {
        return this->payloadMassKg + other.payloadMassKg;
    }

    void executeLaunchSequence() override {
        cout << "\n--- Electromagnetic Mass-Driver Telemetry: " << *this << " ---" << endl;
        if (commandBunker != nullptr) {
            commandBunker->reportCommandSync();
        }
        powerBank.verifyCapacitorCharge();
        checkElectromagneticStages();
        monitorRailAblation();
        cout << "Peak Launch Acceleration: " << fixed << setprecision(1) << gLoadLog.getPeakGForce() << " G" << endl;
        cout << "Orbital Cargo Mass: " << setprecision(2) << payloadMassKg << " kg" << endl;
    }
};

class BallisticSafetyOfficer {
public:
    void abortLaunchAndGround(MassDriverTrack& track) {
        track.railsEnergized = false;
        cout << "Safety Officer Override -> Emergency rail grounding triggered on " << track.trackID << endl;
    }
};

int main() {
    LaunchControlBunker kilimanjaroBunker("BUNKER-KIBO-01", 4950.0);

    ElectromagneticLauncher* trackAlpha = new ElectromagneticLauncher("STARTRAM-GEN2-A", 8.45, 1420.0, 62.5, &kilimanjaroBunker, 1250.00);
    ElectromagneticLauncher* trackBeta = new ElectromagneticLauncher("STARTRAM-GEN2-B", 8.10, 1950.0, 58.0, &kilimanjaroBunker, 980.50);

    MassDriverTrack* launchComplex[2] = { trackAlpha, trackBeta };

    for (int i = 0; i < 2; i++) {
        try {
            launchComplex[i]->executeLaunchSequence();
        } catch (const RailArcFlashException& e) {
            cout << "EXCEPTION CAUGHT -> " << e.what() << endl;
        }
    }

    double totalOrbitalPayload = *trackAlpha + *trackBeta;
    cout << "\nCombined Salvo Orbital Payload Mass: " << fixed << setprecision(2) << totalOrbitalPayload << " kg" << endl;

    BallisticSafetyOfficer safetyOfficer;
    safetyOfficer.abortLaunchAndGround(*trackAlpha);

    cout << "\nActive Mass-Driver Tracks: " << MassDriverTrack::activeTracks << endl;

    for (int i = 0; i < 2; i++) {
        delete launchComplex[i];
    }

    cout << "Active Tracks After Grounding: " << MassDriverTrack::activeTracks << endl;

    return 0;
}
