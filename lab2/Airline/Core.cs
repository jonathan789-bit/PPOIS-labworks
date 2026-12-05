namespace AirlineLab;

public class Address
{
    public string Country { get; set; } = "";
    public string Region { get; set; } = "";
    public string City { get; set; } = "";
    public string Street { get; set; } = "";
    public string Building { get; set; } = "";

    public string GetFullAddress() => string.Join(", ", new[] { Country, Region, City, Street, Building }.Where(p => !string.IsNullOrWhiteSpace(p)));
    public bool Validate() => !string.IsNullOrWhiteSpace(City) && !string.IsNullOrWhiteSpace(Country);
    public double DistanceTo(Address other)
    {
        if (other == null) throw new InvalidPassengerDataException("Target address is null.");
        return City == other.City ? 0 : 100 + City.Length * 7;
    }
}

public class GPSPosition
{
    public double Latitude { get; set; }
    public double Longitude { get; set; }
    public double Altitude { get; set; }

    public void UpdatePosition(double lat, double lon, double alt)
    {
        Latitude = lat; Longitude = lon; Altitude = alt;
    }

    public double CalculateDistance(GPSPosition other)
    {
        if (other == null) throw new AirlineException("Target position is null.");
        var dx = Latitude - other.Latitude;
        var dy = Longitude - other.Longitude;
        return Math.Sqrt(dx * dx + dy * dy) * 111.0;
    }
}
