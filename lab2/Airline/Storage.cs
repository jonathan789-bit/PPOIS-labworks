namespace AirlineLab;

public class Hangar
{
    public string HangarId { get; set; } = "";
    public Address Address { get; set; } = new();
    public int Capacity { get; set; }
    public int OccupiedSlots { get; set; }
    public List<Aircraft> AircraftInside { get; } = new();
    public List<Baggage> BaggageStored { get; } = new();

    public bool ParkAircraft(Aircraft aircraft)
    {
        if (OccupiedSlots >= Capacity) throw new AirlineException($"Hangar {HangarId} is full.");
        if (AircraftInside.Any(a => a.RegistrationNumber == aircraft.RegistrationNumber)) return false;
        AircraftInside.Add(aircraft);
        OccupiedSlots++;
        return true;
    }

    public bool ReleaseAircraft(Aircraft aircraft)
    {
        var removed = AircraftInside.RemoveAll(a => a.RegistrationNumber == aircraft.RegistrationNumber) > 0;
        if (removed) OccupiedSlots = Math.Max(0, OccupiedSlots - 1);
        return removed;
    }

    public bool CheckCapacity() => OccupiedSlots < Capacity;

    public void StoreBaggage(Baggage baggage) => BaggageStored.Add(baggage);

    public string GetOccupancy() => $"{OccupiedSlots}/{Capacity} slots occupied";
}

public class StorageUnit
{
    public string UnitId { get; set; } = "";
    public string ZoneId { get; set; } = "";
    public string Type { get; set; } = "Standard";
    public int Capacity { get; set; }
    public int UsedSpace { get; set; }
    public bool TemperatureControlled { get; set; }
    public bool IsOccupied { get; set; }
    public List<string> Contents { get; } = new();

    public void Allocate() { if (IsOccupied) throw new AirlineException($"Unit {UnitId} is already allocated."); IsOccupied = true; }

    public void Release() { IsOccupied = false; Contents.Clear(); UsedSpace = 0; }

    public bool CheckSpace() => UsedSpace < Capacity;

    public void Store(Baggage baggage)
    {
        if (!CheckSpace()) throw new AirlineException($"Unit {UnitId} is full.");
        Contents.Add(baggage.TagId);
        UsedSpace++;
        IsOccupied = UsedSpace >= Capacity || Contents.Count > 0;
    }

    public Baggage? Retrieve(string tagId)
    {
        if (!Contents.Remove(tagId)) return null;
        UsedSpace = Math.Max(0, UsedSpace - 1);
        IsOccupied = Contents.Count > 0;
        return new Baggage { TagId = tagId, Status = "Retrieved" };
    }

    public bool IsFull() => UsedSpace >= Capacity;

    public string GetStatus() => $"Unit {UnitId}: {UsedSpace}/{Capacity} used, {(IsOccupied ? "occupied" : "free")}";
}

public class StorageZone
{
    public string ZoneId { get; set; } = "";
    public string Name { get; set; } = "";
    public List<StorageUnit> Units { get; } = new();
    public string TemperatureRange { get; set; } = "+15..+25 C";
    public string SecurityLevel { get; set; } = "Standard";

    public IReadOnlyList<StorageUnit> ListUnits() => Units.AsReadOnly();

    public string GetZoneReport() => $"Zone {Name}: {Units.Count(u => u.IsOccupied)}/{Units.Count} units occupied";
}

public class Rack
{
    public string RackId { get; set; } = "";
    public int SlotCount { get; set; }
    public int OccupiedSlots { get; set; }
    public string ZoneId { get; set; } = "";

    public bool StoreItem()
    {
        if (OccupiedSlots >= SlotCount) return false;
        OccupiedSlots++;
        return true;
    }
}
