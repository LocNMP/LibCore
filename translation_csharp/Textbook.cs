// Phụ trách: TV3

using System;
using System.Collections.Generic;

namespace ManageUniversityLibrary.Domain
{
    /// <summary>
    /// Concrete Book subclass representing a university Textbook (C# translation of Textbook.h/.cpp).
    /// Invariant: All Book invariants with IDPrefix == "TB"; Subject non-blank, no ';'.
    /// </summary>
    public sealed class Textbook : Book
    {
        protected override string IDPrefix => "TB";
        public string Subject { get; }

        public Textbook(string id, string name, string author, DateOnly publishDate,
                        DateOnly today, string location, BookStatus status, string subject)
            : base("TB", id, name, author, publishDate, today, location, status)
        {
            Subject = ValidateNonEmptyNoSemicolon(subject, "Môn học của giáo trình không được để trống!");
        }

        public override long GetOverdateFined() => 5000;

        public override string ToCSV() => $"{base.ToCSV()};{Subject}";

        public override List<string> GetSearchKeys()
        {
            var keys = base.GetSearchKeys();
            keys.Add(Subject);
            return keys;
        }
    }
}
