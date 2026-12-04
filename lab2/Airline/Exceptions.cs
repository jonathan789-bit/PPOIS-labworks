namespace AirlineLab;

/// <summary>Base exception for the whole airline system.</summary>
public class AirlineException : Exception
{
    public AirlineException(string message) : base(message) { }
}

public class InsufficientFundsException : AirlineException
{
    public InsufficientFundsException(string message) : base(message) { }
}

public class InvalidPassengerDataException : AirlineException
{
    public InvalidPassengerDataException(string message) : base(message) { }
}

public class BookingNotFoundException : AirlineException
{
    public BookingNotFoundException(string message) : base(message) { }
}

public class InvalidBookingDataException : AirlineException
{
    public InvalidBookingDataException(string message) : base(message) { }
}

public class InvalidBaggageDataException : AirlineException
{
    public InvalidBaggageDataException(string message) : base(message) { }
}

public class BaggageOverweightException : AirlineException
{
    public BaggageOverweightException(string message) : base(message) { }
}

public class AircraftOverloadException : AirlineException
{
    public AircraftOverloadException(string message) : base(message) { }
}

public class AircraftNotAvailableException : AirlineException
{
    public AircraftNotAvailableException(string message) : base(message) { }
}

public class PilotNotAvailableException : AirlineException
{
    public PilotNotAvailableException(string message) : base(message) { }
}

public class InvalidLicenseException : AirlineException
{
    public InvalidLicenseException(string message) : base(message) { }
}
