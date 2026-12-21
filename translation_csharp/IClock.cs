// Phụ trách: TV5

using System;

namespace ManageUniversityLibrary.Domain
{
    /// <summary>
    /// External time dependency interface (C# equivalent of C++17 domain/IClock.h).
    /// </summary>
    public interface IClock
    {
        DateOnly Today();
        TimeOnly Now();
    }
}
