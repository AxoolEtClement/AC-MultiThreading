#include "Simulation/ContactSolver.h"

#include <algorithm>
#include <barrier>
#include <cmath>
#include <iostream>

namespace
{
	[[nodiscard]] float Dot(const sf::Vector2f& _a, const sf::Vector2f& _b) noexcept
	{
		return _a.dot(_b);
	}
}

void ContactSolver::Prepare(vector<Contact>& _contacts, const vector<Body>& _bodies)
{
	solverBodies.resize(_bodies.size());
	for (size_t _i = 0; _i < _bodies.size(); ++_i)
		solverBodies[_i] = { _bodies[_i].velocity, _bodies[_i].inverseMass };

	usedColors.assign(_bodies.size(), 0);
	size_t _counts[65] = {};
	for (Contact& _contact : _contacts)
	{
		const Body& _a = _bodies[_contact.a];
		const Body& _b = _bodies[_contact.b];
		_contact.friction = sqrt(_a.material->friction * _b.material->friction);
		_contact.tangent = sf::Vector2f(-_contact.normal.y, _contact.normal.x);

		uint64_t _mask = 0;
		if (_a.inverseMass > 0.0f) _mask |= usedColors[_contact.a];
		if (_b.inverseMass > 0.0f) _mask |= usedColors[_contact.b];

		_contact.color = countr_one(_mask); // 64 = débordement
		if (_contact.color < 64)
		{
			usedColors[_contact.a] |= 1ull << _contact.color;
			usedColors[_contact.b] |= 1ull << _contact.color;
		}
		++_counts[_contact.color];
	}

	constexpr size_t _minParallel = 1024;
	size_t _offsets[65] = {};
	size_t _end = 0;
	segments.clear();
	for (int _color = 0; _color <= 64; ++_color)
	{
		_offsets[_color] = _end;
		if (_counts[_color] == 0) continue;

		const size_t _begin = _end;
		_end += _counts[_color];
		const bool _parallel = _color < 64 && _counts[_color] >= _minParallel;

		if (!_parallel && !segments.empty() && !segments.back().parallel)
			segments.back().end = _end; // Fusion : une barrière de moins
		else
			segments.push_back({ _begin, _end, _parallel });
	}

	sortedContacts.resize(_contacts.size());
	for (const Contact& _contact : _contacts)
		sortedContacts[_offsets[_contact.color]++] = _contact;
	_contacts.swap(sortedContacts);
}

void ContactSolver::Solve(vector<Contact>& _contacts, vector<Body>& _bodies, const int _iterations, ThreadPool& pool)
{
	Prepare(_contacts, _bodies);

	auto _work = [&](const size_t _thread, const size_t _total, barrier<>* _sync)
	{
		for (int _iteration = 0; _iteration < _iterations; ++_iteration)
		{
			for (const Segment& _segment : segments)
			{
				if (_segment.parallel || _thread == 0)
				{
					const size_t _count = _segment.end - _segment.begin;
					const size_t _first = _segment.parallel ? _segment.begin + _count * _thread / _total : _segment.begin;
					const size_t _last = _segment.parallel ? _segment.begin + _count * (_thread + 1) / _total : _segment.end;
					for (size_t _i = _first; _i < _last; ++_i)
						SolveContact(_contacts[_i], solverBodies.data());
				}
				if (_sync) _sync->arrive_and_wait();
			}
		}
	};
	
	const int _threads = pool.GetThreadCount();
	if (_threads < 2)
	{
		_work(0, 1, nullptr);
	}
	else
	{
		barrier<> _barrier(_threads);
		for (int _thread = 0; _thread < _threads; ++_thread)
			pool.Submit([&, _thread]() { _work(_thread, _threads, &_barrier); });
		pool.WaitIdle();
	}

	for (size_t _i = 0; _i < _bodies.size(); ++_i)
		_bodies[_i].velocity = solverBodies[_i].velocity;
}

void ContactSolver::SolveContact(Contact& _contact, SolverBody* _bodies)
{
	SolverBody& _a = _bodies[_contact.a];
	SolverBody& _b = _bodies[_contact.b];
	sf::Vector2f _va = _a.velocity;
	sf::Vector2f _vb = _b.velocity;

	const float _oldNormal = _contact.normalImpulse;
	_contact.normalImpulse = max(0.0f, _oldNormal + _contact.normalMass * (_contact.bias - Dot(_vb - _va, _contact.normal)));
	const sf::Vector2f _normalImpulse = _contact.normal * (_contact.normalImpulse - _oldNormal);
	_va -= _normalImpulse * _a.inverseMass;
	_vb += _normalImpulse * _b.inverseMass;

	const float _maxFriction = _contact.friction * _contact.normalImpulse;
	const float _oldTangent = _contact.tangentImpulse;
	_contact.tangentImpulse = clamp(_oldTangent - _contact.normalMass * Dot(_vb - _va, _contact.tangent), -_maxFriction, _maxFriction);
	const sf::Vector2f _tangentImpulse = _contact.tangent * (_contact.tangentImpulse - _oldTangent);
	_va -= _tangentImpulse * _a.inverseMass;
	_vb += _tangentImpulse * _b.inverseMass;

	if (_a.inverseMass > 0.0f) _a.velocity = _va;
	if (_b.inverseMass > 0.0f) _b.velocity = _vb;
}
