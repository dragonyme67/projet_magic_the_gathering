#pragma once

class REGLES;

class Action {
public:
    virtual ~Action() = default;
    virtual void demander(int joueur, REGLES& store) const = 0;
};
