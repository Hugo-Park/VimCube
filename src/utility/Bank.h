#ifndef BANK_H
#define BANK_H
#include <cstdint>
#include <map>
#include <vector>
#include <string>

namespace vimcube::bank
{
    static constexpr uint32_t BANK_MAXIMUM = 100;

    class Bank
    {
    private:
        std::map<std::string, std::string> dictionary;
        uint32_t maxBankLimit = 50;

    public:
        Bank() = default;
        const std::map<std::string, std::string>& getDictionary() const;
        std::string getGeneCode(const std::string& nickname) const;
        std::vector<std::string> getAllNickname() const;
        std::vector<std::string> getAllGenecode() const;
        uint32_t getMaxBankLimit() const;
        void setMaxBankLimit(const uint32_t limit);
        bool insertToBank(const std::string& nickname, const std::string& geneCode);
        void deleteItem(const std::string& nickname);
        void clearBank();
    };
}

#endif
