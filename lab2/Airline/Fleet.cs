namespace AirlineLab;

public class Aircraft
{
    public string RegistrationNumber { get; set; } = "";
    public string Model { get; set; } = "";
    public int Capacity { get; set; }
    public double MaxTakeoffWeightTons { get; set; }
    public double FuelLevelPercent { get; set; }
    public string Status { get; set; } = "Grounded";
    public string AssignedPilotId { get; set; } = "";
    public GPSPosition CurrentPosition { get; } = new();

    public DateTime LastMaintenanceDate { get; set; }

    public void AssignPilot(Pilot pilot)
    {
        if (!pilot.ValidateLicense()) throw new InvalidLicenseException($"Pilot {pilot.FullName} has no valid license.");
        AssignedPilotId = pilot.Id.ToString();
        pilot.AssignedAircraftId = RegistrationNumber;
    }

    public void UpdateStatus(string status) => Status = status;

    public void Refuel(double percent) => FuelLevelPercent = Math.Min(100, FuelLevelPercent + percent);

    public void MoveTo(GPSPosition position) => CurrentPosition.UpdatePosition(position.Latitude, position.Longitude, position.Altitude);

    public bool IsAvailable() => Status == "Grounded" && FuelLevelPercent >= 20;

    public string GetDiagnostics() => $"{RegistrationNumber}: {Model}, fuel {FuelLevelPercent}%, status {Status}";
}

public class Airliner : Aircraft
{
    public int SeatCount { get; set; }
    public int CabinClassCount { get; set; } = 1;
    public string ServiceLevel { get; set; } = "Economy";

    public double CalculateRange(double fuelBurnPerHour, double hours) => fuelBurnPerHour * hours * FuelLevelPercent / 100;

    public int BoardPassengers(int passengers)
    {
        if (passengers > SeatCount) throw new AircraftOverloadException($"Cannot board {passengers} passengers: {SeatCount} seats.");
        return passengers;
    }

    public string ConfigureCabin(string level) { ServiceLevel = level; return $"Cabin configured as {level}"; }

    public bool PerformSafetyCheck() => FuelLevelPercent > 0 && !string.IsNullOrWhiteSpace(AssignedPilotId);
}

public class RegionalJet : Aircraft
{
    public double RangeKm { get; set; }
    public int SeatCount { get; set; }
    public bool HasTurboprop { get; set; }
    public int TurnaroundMinutes { get; set; } = 30;

    public string ServeShortHaul(FlightRoute route)
    {
        if (route.DistanceKm > RangeKm) throw new AirlineException($"Route exceeds regional jet range of {RangeKm} km.");
        return $"Serving {route.Origin} -> {route.Destination}";
    }

    public int QuickTurnaround(int minutes) => TurnaroundMinutes = Math.Min(TurnaroundMinutes, minutes);

    public void DeIce() => Status = Status == "Grounded" ? "De-iced" : Status;

    public int BoardPassengers(int passengers)
    {
        if (passengers > SeatCount) throw new AircraftOverloadException($"Cannot board {passengers} passengers: {SeatCount} seats.");
        return passengers;
    }
}

public class CargoPlane : Aircraft
{
    public double CargoVolumeM3 { get; set; }
    public double MaxPayloadTons { get; set; }
    public string DoorType { get; set; } = "Rear ramp";
    public double FloorStrengthTonsPerM2 { get; set; }
    public bool HasCargoLoader { get; set; }
    public int CargoBays { get; set; } = 1;
    public double LoadedWeightTons { get; set; }
    public int ContainerCount { get; set; }
    public bool RequiresLoadmaster { get; set; }

    public void LoadCargo(double weightTons, int containers)
    {
        if (LoadedWeightTons + weightTons > MaxPayloadTons)
            throw new AircraftOverloadException($"Payload {LoadedWeightTons + weightTons} t exceeds max {MaxPayloadTons} t.");
        LoadedWeightTons += weightTons;
        ContainerCount += containers;
    }

    public void UnloadCargo(double weightTons, int containers)
    {
        LoadedWeightTons = Math.Max(0, LoadedWeightTons - weightTons);
        ContainerCount = Math.Max(0, ContainerCount - containers);
    }

    public double CalculateBalance() => MaxPayloadTons == 0 ? 0 : LoadedWeightTons / MaxPayloadTons;

    public string SecureCargo() => $"{ContainerCount} containers secured, load factor {CalculateBalance():P0}";

    public bool IsOverloaded() => LoadedWeightTons > MaxPayloadTons;

    public string GetCapacityReport() => $"Volume {CargoVolumeM3} m3, payload {LoadedWeightTons}/{MaxPayloadTons} t, bays {CargoBays}";
}

public class GroundSupportEquipment
{
    public string EquipmentId { get; set; } = "";
    public string Type { get; set; } = "";
    public string FuelType { get; set; } = "Diesel";
    public DateTime LastServiceDate { get; set; }
    public string Status { get; set; } = "Idle";

    public void StartEngine() => Status = "Running";
    public void Shutdown() => Status = "Idle";
    public void Service(DateTime date) { LastServiceDate = date; Status = "Serviced"; }
    public bool Inspect() => Status != "Broken";
    public void MoveTo(GPSPosition position) { /* reposition equipment */ }
}
