using AirlineLab;
using Xunit;

public class AirlineTests
{
    [Fact]
    public void Address_GetFullAddress_JoinsParts()
    {
        var address = new Address { Country = "Belarus", City = "Minsk", Street = "Independence Ave", Building = "1" };
        Assert.Equal("Belarus, Minsk, Independence Ave, 1", address.GetFullAddress());
    }

    [Fact]
    public void Booking_Confirm_RejectsInvalidPrice()
    {
        var booking = new Booking { Price = 0 };
        Assert.Throws<InvalidBookingDataException>(booking.Confirm);
    }

    [Fact]
    public void Booking_FinalPrice_BusinessHasPremium()
    {
        var booking = new Booking { Price = 100, FareClass = "Business" };
        Assert.Equal(150m, booking.CalculateFinalPrice());
    }

    [Fact]
    public void Payment_Process_ThrowsWhenInsufficientFunds()
    {
        var payment = new Payment { Amount = 100 };
        Assert.Throws<InsufficientFundsException>(() => payment.Process(50));
    }

    [Fact]
    public void Baggage_CheckIn_ThrowsWhenOverweight()
    {
        var baggage = new Baggage { TagId = "T1", WeightKg = 40 };
        Assert.Throws<BaggageOverweightException>(() => baggage.CheckIn("FL1"));
    }

    [Fact]
    public void Airline_CreateBooking_RequiresAvailableAircraft()
    {
        var airline = new Airline { Name = "TestAir" };
        var passenger = airline.RegisterPassenger("Jane Doe", "MP7654321", "jane@example.com", "+123");
        var route = new FlightRoute { Origin = "A", Destination = "B", DistanceKm = 100 };
        var grounded = new Airliner { RegistrationNumber = "X1", SeatCount = 10, FuelLevelPercent = 5 };

        Assert.Throws<AircraftNotAvailableException>(() =>
            airline.CreateBooking(passenger, route, grounded, "1A", 100));
    }

    [Fact]
    public void Airline_CancelBooking_ThrowsWhenNotFound()
    {
        var airline = new Airline { Name = "TestAir" };
        Assert.Throws<BookingNotFoundException>(() => airline.CancelBooking("nope"));
    }

    [Fact]
    public void LoyaltyProgram_Redeem_ThrowsWhenNotEnoughPoints()
    {
        var loyalty = new LoyaltyProgram();
        Assert.Throws<InsufficientFundsException>(() => loyalty.RedeemPoints(10));
    }

    [Fact]
    public void Pilot_AssignFlight_ThrowsWithExpiredLicense()
    {
        var pilot = new Pilot { Id = 1, FullName = "Old Pilot", TotalFlightHours = 100, LicenseExpiry = DateTime.UtcNow.AddYears(-1) };
        var aircraft = new Airliner { RegistrationNumber = "X2", SeatCount = 5 };
        Assert.Throws<InvalidLicenseException>(() => pilot.AssignFlight("FL1", aircraft));
    }

    [Fact]
    public void CargoPlane_LoadCargo_ThrowsWhenOverloaded()
    {
        var plane = new CargoPlane { RegistrationNumber = "X3", MaxPayloadTons = 10 };
        Assert.Throws<AircraftOverloadException>(() => plane.LoadCargo(11, 1));
    }

    [Fact]
    public void Salary_CalculateNet_SubtractsTax()
    {
        var salary = new Salary { BaseAmount = 1000, Bonus = 0, TaxRate = 0.10 };
        Assert.Equal(900m, salary.CalculateNet());
    }

    [Fact]
    public void ProfitAnalyzer_NetProfit_IsComputedAfterTax()
    {
        var analyzer = new ProfitAnalyzer { Revenue = 1000, Expenses = 500, TaxRate = 0.20 };
        Assert.Equal(400m, analyzer.NetProfit());
        Assert.True(analyzer.IsProfitable());
    }
}
