#ifndef LIBRARY_H
#define LIBRARY_H

#include "Book.h"
#include "Librarian.h"
#include "Reader.h"
#include "BorrowingSlip.h"
#include "CommonUtils.h"

#include <iostream>
#include <memory>
#include <stdexcept>
#include <string>
#include <unordered_map>
#include <vector>

class Library
{
private:
    std::string sName;
    std::unordered_map<std::string, std::unique_ptr<Book>> dBookStorage;
    std::vector<Book*> bookOrder;

    std::unordered_map<std::string, std::unique_ptr<Librarian>> dList_of_Librarian;
    std::vector<Librarian*> librarianOrder;

    std::unordered_map<std::string, std::unique_ptr<Reader>> dList_of_Reader;
    std::vector<Reader*> readerOrder;

    std::vector<std::shared_ptr<BorrowingSlip>> lList_of_BorrowingSlip;

    void SetName(const std::string& value);

    template <typename T>
    T* FindById(const std::unordered_map<std::string, std::unique_ptr<T>>& storage, const std::string& id) const
    {
        if (StringUtils::IsNullOrWhiteSpace(id))
        {
            return nullptr;
        }

        std::string key = StringUtils::Trim(StringUtils::ToUpper(id));
        auto it = storage.find(key);
        if (it != storage.end())
        {
            return it->second.get();
        }
        return nullptr;
    }

    template <typename T>
    bool AddIfNotExists(std::unordered_map<std::string, std::unique_ptr<T>>& storage,
                        std::vector<T*>& order,
                        std::unique_ptr<T> item,
                        const std::string& duplicateMessage)
    {
        if (item == nullptr)
        {
            throw std::invalid_argument("Đối tượng thêm vào không được rỗng!");
        }

        std::string key = StringUtils::Trim(StringUtils::ToUpper(item->GetID()));
        if (storage.find(key) != storage.end())
        {
            std::cout << duplicateMessage << std::endl;
            return false;
        }

        T* rawPtr = item.get();
        storage.emplace(key, std::move(item));
        order.push_back(rawPtr);
        return true;
    }

public:
    Library(const std::string& name);
    ~Library();

    std::string GetName() const { return this->sName; }
    const std::vector<Book*>& GetBookStorage() const { return this->bookOrder; }
    const std::vector<Librarian*>& GetList_of_Librarian() const { return this->librarianOrder; }
    const std::vector<Reader*>& GetList_of_Reader() const { return this->readerOrder; }
    const std::vector<std::shared_ptr<BorrowingSlip>>& GetList_of_BorrowingSlip() const { return this->lList_of_BorrowingSlip; }

    Book* FindBook(const std::string& id) const;
    Reader* FindReader(const std::string& id) const;
    Librarian* FindLibrarian(const std::string& id) const;
    std::shared_ptr<BorrowingSlip> FindSlip(const std::string& slipId) const;

    std::vector<Book*> SearchBook(const std::string& keyword) const;
    void AddSlip(std::shared_ptr<BorrowingSlip> slip);

    std::vector<std::shared_ptr<BorrowingSlip>> GetAllWaitingForPickupSlip() const;
    std::vector<std::shared_ptr<BorrowingSlip>> GetIndividualWaitingForPickupSlips(const std::string& readerId) const;
    std::vector<std::shared_ptr<BorrowingSlip>> GetIndividualActiveSlips(const std::string& readerId) const;
    std::vector<std::shared_ptr<BorrowingSlip>> GetReaderHistory(const std::string& readerId, int limit = 5) const;

    bool AddBook(std::unique_ptr<Book> book);
    bool RemoveBook(const std::string& id);
    bool AddReader(std::unique_ptr<Reader> reader);
    bool RemoveReader(const std::string& id);
    bool AddLibrarian(std::unique_ptr<Librarian> librarian);

    void AdjustBookStatusWhenInterupted();
};

#endif
