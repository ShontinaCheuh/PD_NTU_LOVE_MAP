#include "Location.h"
using namespace std;

Location::Location(const DataRecord& record)
    : id(record.getInt("id")),
      name(record.getText("name")),
      description(record.getText("description")),
      finalLocation(record.getInt("final") == 1)
{
}

int Location::getId() const
{
    return this->id;
}

string Location::getName() const
{
    return this->name;
}

string Location::getDescription() const
{
    return this->description;
}

bool Location::isFinal() const
{
    return this->finalLocation;
}
