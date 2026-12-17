#ifndef INFRASTRUCTURE_CSV_STORAGE_H
#define INFRASTRUCTURE_CSV_STORAGE_H

// Phụ trách: TV5

#include "domain/ports/IStorage.h"

#include <random>
#include <string>
#include <vector>

// Infrastructure persistence implementation backed by UTF-8 CSV files (RAII streams).
class CsvStorage : public IStorage
{
private:
    std::string bookFile;
    std::string readerFile;
    std::string librarianFile;
    std::string slipFile;
    std::mt19937 rng;

    int RandNext(int maxExclusive);
    int RandNext(int minInclusive, int maxExclusive);
    std::string PickRandom(const std::vector<std::string>& arr);
    std::string RandomName();
    std::string RandomNameWithTitle();
    std::string RandomPhone();
    std::string RandomDate();

    static bool FileExists(const std::string& path);
    static std::vector<std::string> ReadAllLines(const std::string& path);
    static void WriteAllLines(const std::string& path, const std::vector<std::string>& lines);

    void GenerateLibrarians();
    void GenerateReaders(int numStudents, int numLecturers);
    void GenerateBooks(int numTextbooks, int numRefBooks, int numTheses);
    void EnsureDataGenerated();

    void LoadBooks(Library& lib);
    void LoadReaders(Library& lib);
    void LoadLibrarians(Library& lib);
    void LoadSlips(Library& lib);

public:
    explicit CsvStorage(const std::string& directory = ".");

    void Load(Library& lib) override;
    void Save(const Library& lib) override;
};

#endif
