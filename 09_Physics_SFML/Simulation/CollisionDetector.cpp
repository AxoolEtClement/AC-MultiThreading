#include "Simulation/CollisionDetector.h"

#include <algorithm>
#include <cmath>

#include "Common/ThreadPool.h"

namespace
{
	float Dot(const sf::Vector2f _a, const sf::Vector2f _b)
	{
		return _a.x * _b.x + _a.y * _b.y;
	}
}

CollisionDetector::CollisionDetector(const PhysicsSettings& _settings)
	: settings(_settings)
{
	grid.Configure(settings.worldWidth, settings.worldHeight, 2.0f * max(settings.maxRadius, settings.pegRadius));
}

void CollisionDetector::BroadPhase(const vector<Body>& _bodies, const int _firstMoving, ThreadPool& _threadPool)
{
	grid.Build(static_cast<int>(_bodies.size()), [&_bodies](const int _index) { return _bodies[_index].position; });
	constexpr int _batchSize = 256;
	const int _batchCount = (_bodies.size() - _firstMoving + _batchSize - 1) / _batchSize;
	for (auto& vector : multithreadedPairs)
		vector.clear();

	multithreadedPairs.resize(_batchCount);
	const std::function<void(int, int, int)> _task = [&](int _batchIndex, int _begin, int _end)
	{
		const int _beginOffset = _begin + _firstMoving;
		const int _endOffset = _end + _firstMoving;
		for (int _index = _beginOffset; _index < _endOffset; ++_index)
		{
			const Body& _body = _bodies[_index];
			const int _cellX = grid.CellX(grid.CellOf(_index));
			const int _cellY = grid.CellY(grid.CellOf(_index));

			const int _minY = max(_cellY - 1, 0);
			const int _minX = max(_cellX - 1, 0);

			const int _maxY = min(_cellY + 1, grid.GetRowCount() - 1);
			const int _maxX = min(_cellX + 1, grid.GetColumnCount() - 1);

			for (int _y = _minY; _y <= _maxY; ++_y)
			{
				for (int _x = _minX; _x <= _maxX; ++_x)
				{
					const int _cell = grid.CellAt(_x, _y);
					const int _cellStart = grid.CellBegin(_cell);
					const int _cellEnd = grid.CellEnd(_cell);
					for (int _slot = _cellStart; _slot < _cellEnd; ++_slot)
					{
						const int _other = grid.ItemAt(_slot);
						if (_other >= _firstMoving && _other <= _index)
						{
							continue; // Deux corps mobiles : chaque paire une seule fois. Contre un picot : toujours
						}
						const Body& _otherBody = _bodies[_other];
						const float _reach = _body.radius + _otherBody.radius;
						if (abs(_body.position.x - _otherBody.position.x) < _reach && abs(_body.position.y - _otherBody.position.y) < _reach)
						{
							multithreadedPairs[_batchIndex].push_back({ .a = _index, .b = _other });
						}
					}
				}
			}
		}
	};

	_threadPool.ParallelFor(_bodies.size() - _firstMoving, 256, _task);

	/*for (auto & multithreadedPair : multithreadedPairs)
		pairs.insert(pairs.end(), multithreadedPair.begin(), multithreadedPair.end());*/
}

void CollisionDetector::NarrowPhase(const vector<Body>& _bodies, const float _subDeltaTime)
{
	contacts.clear();
	for (const std::vector<Pair>& _pairs : multithreadedPairs)
		for (const Pair& _pair : _pairs)
		{
			const Body& _a = _bodies[_pair.a];
			const Body& _b = _bodies[_pair.b];
			const sf::Vector2f _delta = _b.position - _a.position;
			const float _distanceSquared = Dot(_delta, _delta);
			const float _reach = _a.radius + _b.radius;
			if (_distanceSquared >= _reach * _reach || _distanceSquared < 1e-8f)
			{
				continue; // Boîtes qui se touchent, cercles qui ne se touchent pas
			}

			const Material* _materialA = _a.material.get(); // On garde les matériaux vivants pendant le calcul
			const Material* _materialB = _b.material.get();
			const float _restitution = max(_materialA->restitution, _materialB->restitution);

			const float _distance = sqrt(_distanceSquared);
			Contact _contact;
			_contact.a = _pair.a;
			_contact.b = _pair.b;
			_contact.normal = _delta / _distance;
			_contact.normalMass = 1.0f / (_a.inverseMass + _b.inverseMass);

			/* Vitesse de séparation visée : rebond si le choc est franc, sinon on corrige doucement la pénétration */
			const float _approachSpeed = -Dot(_b.velocity - _a.velocity, _contact.normal);
			const float _bounce = _approachSpeed > 30.0f ? _restitution * _approachSpeed : 0.0f;
			const float _penetration = _reach - _distance;
			const float _push = settings.positionCorrection * max(0.0f, _penetration - 0.2f) / _subDeltaTime;
			_contact.bias = max(_bounce, _push);
			contacts.push_back(_contact);
		}
}
