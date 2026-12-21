// Phụ trách: TV5

using System;

namespace ManageUniversityLibrary.Domain
{
    /// <summary>
    /// Value Object representing a daytime librarian shift [Start, End).
    /// Invariant: Start &lt; End (no overnight shifts).
    /// Implements IEquatable&lt;Shift&gt; to preserve C++ value-equality semantics.
    /// </summary>
    public sealed class Shift : IEquatable<Shift>
    {
        public TimeOnly Start { get; }
        public TimeOnly End { get; }

        public Shift(TimeOnly start, TimeOnly end)
        {
            if (start >= end)
            {
                throw new ArgumentException(
                    "Ca trực không hợp lệ! Giờ bắt đầu phải nhỏ hơn giờ kết thúc (không hỗ trợ ca qua đêm)!"
                );
            }
            Start = start;
            End = end;
        }

        public bool IsInShift(TimeOnly currentTime)
        {
            return Start <= currentTime && currentTime < End;
        }

        public string GetShiftInfo()
        {
            return $"{Start:HH:mm} - {End:HH:mm}";
        }

        public bool Equals(Shift? other)
        {
            if (other is null) return false;
            return Start == other.Start && End == other.End;
        }

        public override bool Equals(object? obj) => Equals(obj as Shift);
        public override int GetHashCode() => HashCode.Combine(Start, End);
        public static bool operator ==(Shift? left, Shift? right) => Equals(left, right);
        public static bool operator !=(Shift? left, Shift? right) => !Equals(left, right);
    }
}
