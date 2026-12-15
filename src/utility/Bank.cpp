#include "Bank.h"
#include <stdexcept>

namespace vimcube::bank
{
    /*
        Function Name : getDictionary
        Parameters : -
        Return Type : const std::map<std::string, std::string>&
        Description : get dictionary
    */
    const std::map<std::string, std::string>& Bank::getDictionary() const
    {
        return this->dictionary;
    }

    /*
        Function Name : getGeneCode
        Parameters : const std::string& nickname
        Return Type : std::string
        Description : Get gene code of given nickname
    */
    std::string Bank::getGeneCode(const std::string& nickname) const
    {
        auto it = this->dictionary.find(nickname);
        if (it == this->dictionary.end()) return "";
        return it->second;
    }

    /*
        Function Name : getAllNickname
        Parameters : -
        Return Type : std::vector<std::string>
        Description : Get all nicknames of dictionary
    */
    std::vector<std::string> Bank::getAllNickname() const
    {
        std::vector<std::string> names;
        names.reserve(this->dictionary.size());

        for (const auto& pair : this->dictionary)
        {
            names.push_back(pair.first);
        }

        return names;
    }

    /*
        Function Name : getAllGenecode
        Parameters : -
        Return Type : std::vector<std::string>
        Description : Get all gene codes of dictionary
    */
    std::vector<std::string> Bank::getAllGenecode() const
    {
        std::vector<std::string> codes;
        codes.reserve(this->dictionary.size());

        for (const auto& pair : this->dictionary)
        {
            codes.push_back(pair.second);
        }

        return codes;

    }

    /*
        Function Name : getMaxBankLimit
        Parameters : -
        Return Type : uint32_t
        Description : Get maxBankLimit
    */
    uint32_t Bank::getMaxBankLimit() const
    {
        return this->maxBankLimit;
    }

    /*
        Function Name : setMaxBankLimit
        Parameters : const uint32_t limit
        Return Type : void
        Description : Set maxBankLimit
    */
    void Bank::setMaxBankLimit(const uint32_t limit)
    {
        try {
            this->maxBankLimit = limit;
        }
        catch (std::out_of_range& e) {
            return;
        }
    }

    /*
        Function Name : insertToBank
        Parameters : const std::string& nickname, const std::string& geneCode
        Return Type : bool
        Description : Insert item to dictionary (success if true)
    */
    bool Bank::insertToBank(const std::string& nickname, const std::string& geneCode)
    {
        if (this->dictionary.size() >= this->maxBankLimit) return false;
        this->dictionary[nickname] = geneCode;
        return true;
    }

    /*
        Function Name : deleteItem
        Parameters : const std::string& nickname
        Return Type : void
        Description : Delete an item by given nickname
    */
    void Bank::deleteItem(const std::string& nickname)
    {
        this->dictionary.erase(nickname);
    }

    /*
        Function Name : clearBank
        Parameters : -
        Return Type : void
        Description : Clear dictionary
    */
    void Bank::clearBank()
    {
        this->dictionary.clear();
    }
}
