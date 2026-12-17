#ifndef DOMAIN_PORTS_ISTORAGE_H
#define DOMAIN_PORTS_ISTORAGE_H

// Phụ trách: TV5

class Library;

// External persistence dependency interface declared by Domain Core (Dependency Inversion).
// Implemented by CsvStorage (Infrastructure) and FakeStorage (tests).
class IStorage
{
public:
    virtual void Load(Library& lib) = 0;
    virtual void Save(const Library& lib) = 0;
    virtual ~IStorage() = default;
};

#endif
