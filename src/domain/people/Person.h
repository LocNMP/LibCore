#ifndef DOMAIN_PEOPLE_PERSON_H
#define DOMAIN_PEOPLE_PERSON_H

// Phụ trách: TV3

#include "domain/common/IIdentifiable.h"
#include "domain/common/IToCSV.h"

#include <string>
#include <utility>
#include <vector>

// Abstract Domain Entity representing a person registered in the library system.
// Invariant:
//   - sID matches "<IDPrefix><digits>" (non-empty numeric suffix, uppercase, no ';')
//   - sName is non-blank and contains no ';'
//   - sPhoneNumber consists of exactly 10 ASCII digits
//   - No empty/invalid Person instance can ever be constructed (no default constructor)
class Person : public IToCSV, public IIdentifiable
{
private:
    std::string sID;
    std::string sName;
    std::string sPhoneNumber;

protected:
    virtual std::string GetIDPrefix() const = 0;

    static std::string ValidateAndNormalizeID(const std::string& value, const std::string& prefix);
    static std::string ValidateNonEmptyNoSemicolon(const std::string& value, const std::string& emptyError);
    static std::string ValidatePhoneNumber(const std::string& value);

    Person(const std::string& prefix,
           const std::string& id,
           const std::string& name,
           const std::string& phoneNumber);

public:
    virtual ~Person() = default;

    std::string GetID() const override { return this->sID; }
    std::string GetName() const { return this->sName; }
    std::string GetPhoneNumber() const { return this->sPhoneNumber; }

    void UpdatePhoneNumber(const std::string& newPhoneNumber);
    std::string ToCSV() const override;
    virtual std::vector<std::pair<std::string, std::string>> GetDetails() const;
};

#endif
