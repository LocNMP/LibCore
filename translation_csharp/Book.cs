// Phụ trách: TV3
// TODO(TV3): dịch lớp trừu tượng Book, giữ nguyên invariant và hợp đồng public.

using System;
using System.Collections.Generic;
using System.Globalization;
using System.Linq;

namespace ManageUniversityLibrary.Domain
{
    public enum BookStatus { Available, Reserved, Borrowed, Damaged, Lost }

    /// <summary>
    /// Abstract Domain Entity Book (C# translation of C++17 domain/Book.h/.cpp).
    /// Invariant:
    ///   - ID matches "&lt;IDPrefix&gt;&lt;digits&gt;" (non-empty numeric suffix, uppercase, no ';')
    ///   - Name, Author, Location non-blank, no ';'
    ///   - 1800 &lt;= PublishDate.Year and PublishDate &lt;= today at creation
    ///   - No empty default constructor (object is always valid from construction)
    /// </summary>
    public abstract class Book
    {
        protected abstract string IDPrefix { get; }

        public string ID { get; }
        public string Name { get; }
        public string Author { get; }
        public DateOnly PublishDate { get; }
        public string Location { get; private set; }
        public BookStatus Status { get; private set; }

        protected Book(string prefix, string id, string name, string author,
                       DateOnly publishDate, DateOnly today, string location, BookStatus status)
        {
            ID = ValidateAndNormalizeID(id, prefix);
            Name = ValidateNonEmptyNoSemicolon(name, "Tên sách không được để trống!");
            Author = ValidateNonEmptyNoSemicolon(author, "Tác giả không được để trống!");
            if (publishDate.Year < 1800 || publishDate > today)
            {
                throw new ArgumentException("Năm xuất bản không hợp lệ!");
            }
            PublishDate = publishDate;
            Location = ValidateNonEmptyNoSemicolon(location, "Vị trí sách không hợp lệ!");
            Status = status;
        }

        protected static string ValidateAndNormalizeID(string value, string prefix)
        {
            if (string.IsNullOrWhiteSpace(value)) throw new ArgumentException("Mã sách không được để trống!");
            if (value.Contains(';')) throw new ArgumentException("Không được dùng dấu ';' trong dữ liệu!");
            string normalized = value.Trim().ToUpperInvariant();
            if (normalized.StartsWith(prefix, StringComparison.Ordinal))
            {
                string suffix = normalized.Substring(prefix.Length);
                if (string.IsNullOrEmpty(suffix) || !suffix.All(char.IsDigit))
                    throw new ArgumentException($"Hậu tố sau tiền tố '{prefix}' của mã sách chỉ có thể là số!");
                return normalized;
            }
            if (!normalized.All(char.IsDigit))
                throw new ArgumentException($"Hậu tố sau tiền tố '{prefix}' của mã sách chỉ có thể là số!");
            return prefix + normalized;
        }

        protected static string ValidateNonEmptyNoSemicolon(string value, string emptyError)
        {
            if (string.IsNullOrWhiteSpace(value)) throw new ArgumentException(emptyError);
            if (value.Contains(';')) throw new ArgumentException("Không được dùng dấu ';' trong dữ liệu!");
            return value;
        }

        public abstract long GetOverdateFined();

        public void UpdateLocation(string newLocation)
        {
            Location = ValidateNonEmptyNoSemicolon(newLocation, "Vị trí sách không hợp lệ!");
        }

        public void ChangeStatus(BookStatus newStatus)
        {
            if (!Enum.IsDefined(typeof(BookStatus), newStatus))
                throw new ArgumentException("Trạng thái truyền vào không hợp lệ!");
            Status = newStatus;
        }

        public virtual string ToCSV()
        {
            string pub = PublishDate.ToString("dd/MM/yyyy", CultureInfo.InvariantCulture);
            return $"{ID};{Name};{Author};'{pub}';{Location};{Status}";
        }

        public virtual List<string> GetSearchKeys() => new List<string> { ID, Name, Author, Location };
    }
}

