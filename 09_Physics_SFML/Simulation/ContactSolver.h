#pragma once

#include <vector>
#include <cstdint>

#include "Simulation/PhysicsTypes.h"
#include "Common/ThreadPool.h"

using namespace std;

/*
* Le solveur à impulsions : plusieurs passes sur tous les contacts, chacune corrige les vitesses.
* Gauss-Seidel : chaque contact voit les vitesses déjà corrigées par les contacts d'avant.
* Attention : un contact écrit dans les DEUX corps qu'il relie.
*/
class ContactSolver
{
public:
    void Solve(vector<Contact>& _contacts, vector<Body>& _bodies, const int _iterations, ThreadPool& pool);

private:
    struct SolverBody { sf::Vector2f velocity; float inverseMass; };
    struct Segment { size_t begin; size_t end; bool parallel; };

    void Prepare(vector<Contact>& _contacts, const vector<Body>& _bodies);
    static void SolveContact(Contact& _contact, SolverBody* _bodies);

    vector<SolverBody> solverBodies;
    vector<uint64_t> usedColors;
    vector<Contact> sortedContacts;
    vector<Segment> segments;
};