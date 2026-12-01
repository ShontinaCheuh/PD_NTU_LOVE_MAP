#include "Character.h"
using namespace std;

Character::Character(const string& n, const string& d) : name(n), description(d)
{
}

Character::~Character()
{
}

string Character::getName() const
{
    return this->name;
}

string Character::getDescription() const
{
    return this->description;
}
