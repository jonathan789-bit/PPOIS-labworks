namespace AirlineLab;

public class Baggage
{
    public string TagId { get; set; } = "";
    public double WeightKg { get; set; }
    public int OwnerPassengerId { get; set; }
    public string Destination { get; set; } = "";
    public string Status { get; set; } = "CheckedIn";
    public string Dimensions { get; set; } = "";
    public bool SpecialHandling { get; set; }
    public string FlightId { get; set; } = "";

    public void CheckIn(string flightId)
    {
        if (WeightKg > 32) throw new BaggageOverweightException($"Baggage {TagId} exceeds 32 kg limit.");
        if (string.IsNullOrWhiteSpace(TagId)) throw new InvalidBaggageDataException("Tag is required.");
        FlightId = flightId;
        Status = "CheckedIn";
    }

    public void Load() => Status = "Loaded";

    public void Unload() => Status = "Unloaded";

    public void UpdateStatus(string status) => Status = status;

    public string GetTrackingInfo() => $"Baggage {TagId}: {Status} on flight {FlightId} to {Destination}";
}

public class SpecialBaggage : Baggage
{
    public string HandlingType { get; set; } = "Perishable";
    public double TemperatureRequired { get; set; }
    public DateTime ExpiryDate { get; set; }
    public string StorageConditions { get; set; } = "";
    public string HazardClass { get; set; } = "";
    public bool RequiresCooling { get; set; }
    public bool RequiresApproval { get; set; }
    public DateTime InspectionDate { get; set; }

    private bool _approved;

    public bool ValidateConditions()
    {
        if (RequiresCooling && string.IsNullOrWhiteSpace(StorageConditions))
            throw new InvalidBaggageDataException("Cooling baggage requires storage conditions.");
        return true;
    }

    public void Cool(double temperature) { TemperatureRequired = temperature; RequiresCooling = true; }

    public string Inspect() { InspectionDate = DateTime.UtcNow; return $"Inspected {HandlingType} baggage {TagId}"; }

    public void Approve() { if (ExpiryDate < DateTime.UtcNow) throw new InvalidBaggageDataException("Baggage already expired."); _approved = true; }

    public void SetStorageConditions(string conditions) => StorageConditions = conditions;

    public bool CheckExpiry() => ExpiryDate > DateTime.UtcNow;

    public string GetHandlingInstructions() =>
        $"{HandlingType}; keep at {TemperatureRequired} C; hazard class {(string.IsNullOrWhiteSpace(HazardClass) ? "none" : HazardClass)}";

    public string EscalateIssue(string issue) => $"Special baggage {TagId} escalated: {issue}";
}
