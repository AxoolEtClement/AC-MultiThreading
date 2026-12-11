#include "Simulation/ContactSolver.h"

#include <algorithm>
#include <cmath>
#include <thread>

namespace
{
	[[nodiscard]] float Dot(const sf::Vector2f& _a, const sf::Vector2f& _b) noexcept
	{
		return _a.dot(_b);
	}
}

void ContactSolver::Solve(vector<Contact>& _contacts, vector<Body>& _bodies, const int _iterations) const
{
	
	for (Contact& _contact : _contacts)
	{
		_contact.friction = sqrt(_bodies[_contact.a].material->friction * _bodies[_contact.b].material->friction);
		_contact.tangent = sf::Vector2f(-_contact.normal.y, _contact.normal.x);
	}
	
	constexpr size_t _threadCount = 4;
	const size_t _count = _contacts.size();

	for (int _iteration = 0; _iteration < _iterations; ++_iteration)
	{
		std::vector<std::jthread> _threads;
		_threads.reserve(_threadCount);
		for (size_t i = 0; i < _threadCount; ++i)
		{
			const size_t _start = i * _count / _threadCount;
			const size_t _end = (i + 1) * _count / _threadCount;
			_threads.emplace_back([this, &_contacts, &_bodies, _start, _end]()
			{
				for (size_t j = _start; j < _end; ++j)
					SolveContact(_contacts[j], _bodies);
			});
		}
	}
	
}

inline void ContactSolver::SolveContact(Contact& _contact, vector<Body>& _bodies) const
{
	Body& _a = _bodies[_contact.a];
	Body& _b = _bodies[_contact.b];

	/* Impulsion normale : cumulée et jamais négative (un contact pousse, il ne tire pas) */
	const float _normalSpeed = Dot(_b.velocity - _a.velocity, _contact.normal);
	const float _oldNormal = _contact.normalImpulse;
	_contact.normalImpulse = max(0.0f, _oldNormal + _contact.normalMass * (_contact.bias - _normalSpeed));
	const sf::Vector2f _normalImpulse = _contact.normal * (_contact.normalImpulse - _oldNormal);
	_a.velocity -= _normalImpulse * _a.inverseMass; // On écrit dans a ET dans b
	_b.velocity += _normalImpulse * _b.inverseMass;

	/* Frottement : limité par l'impulsion normale (loi de Coulomb), coefficient moyen des deux matériaux */
	const float _tangentSpeed = Dot(_b.velocity - _a.velocity, _contact.tangent);
	const float _maxFriction = _contact.friction * _contact.normalImpulse;
	const float _oldTangent = _contact.tangentImpulse;
	_contact.tangentImpulse = clamp(_oldTangent - _contact.normalMass * _tangentSpeed, -_maxFriction, _maxFriction);
	const sf::Vector2f _tangentImpulse = _contact.tangent * (_contact.tangentImpulse - _oldTangent);
	_a.velocity -= _tangentImpulse * _a.inverseMass;
	_b.velocity += _tangentImpulse * _b.inverseMass;
}
