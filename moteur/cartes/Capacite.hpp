#pragma once

class REGLES;                               // store CHR++

class Capacite {
public:
    virtual ~Capacite() = default;
    virtual void projeter(int objet, int numero, REGLES& store) const = 0;   // numero : rang sur carte
};
