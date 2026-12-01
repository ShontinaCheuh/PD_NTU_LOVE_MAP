#include "Item.h"
using namespace std;

Item::Item(const DataRecord& record)
    : id(record.getInt("id")),
      name(record.getText("name")),
      description(record.getText("description"))
{
}

int Item::getId() const
{
    return this->id;
}

string Item::getName() const
{
    return this->name;
}

string Item::getDescription() const
{
    return this->description;
}
