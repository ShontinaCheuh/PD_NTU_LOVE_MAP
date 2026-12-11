#include <iostream>
#include "MaleLead.h"
#include "Config.h"
#include "ConsoleUI.h"
using namespace std;

MaleLead::MaleLead(const DataRecord& record)
    : Character(record.getText("name"), record.getText("description")),
      id(record.getInt("id")),
      chooseText(record.getText("choose_text")),
      sprite(record.getValue("sprite")),
      affection(AFFECTION_MIN),
      familiarity(0)
{
}

int MaleLead::getId() const
{
    return this->id;
}

string MaleLead::getChooseText() const
{
    return this->chooseText;
}

string MaleLead::getSprite() const
{
    return this->sprite;
}

int MaleLead::getAffection() const
{
    return this->affection;
}

int MaleLead::getFamiliarity() const
{
    return this->familiarity;
}

void MaleLead::addAffection(int amount)
{
    this->affection = this->affection + amount;
    // 若超出上下限，則固定在上下限
    if(this->affection > AFFECTION_MAX)
        this->affection = AFFECTION_MAX;
    if(this->affection < AFFECTION_MIN)
        this->affection = AFFECTION_MIN;
}

void MaleLead::addFamiliarity(int amount)
{
    this->familiarity = this->familiarity + amount;
}

void MaleLead::showProfile() const
{
    printField("攻略對象", this->name);
    printField("好感度", heartBar(this->affection, AFFECTION_MAX));
    printField("熟悉度", to_string(this->familiarity));
}
