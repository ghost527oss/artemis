#include "PhysicsWorld.h"

#if defined(__has_include)
#  if __has_include(<Jolt/Jolt.h>)
#    define WC_HAS_JOLT 1
#  endif
#endif

#if WC_HAS_JOLT

#include <Jolt/Jolt.h>
#include <Jolt/RegisterTypes.h>
#include <Jolt/Core/Factory.h>
#include <Jolt/Core/TempAllocator.h>
#include <Jolt/Core/JobSystemThreadPool.h>
#include <Jolt/Physics/PhysicsSystem.h>
#include <Jolt/Physics/Collision/Shape/BoxShape.h>
#include <Jolt/Physics/Collision/Shape/SphereShape.h>
#include <Jolt/Physics/Body/BodyCreationSettings.h>
#include <Jolt/Physics/Body/Body.h>
#include <Jolt/Physics/Body/BodyID.h>
#include <Jolt/Physics/Body/BodyInterface.h>
#include <thread>
#include <vector>
#include <map>

namespace {

namespace Layers {
static constexpr JPH::ObjectLayer NON_MOVING = 0;
static constexpr JPH::ObjectLayer MOVING = 1;
static constexpr JPH::ObjectLayer NUM_LAYERS = 2;
}
namespace BroadPhaseLayers {
static constexpr JPH::BroadPhaseLayer NON_MOVING(0);
static constexpr JPH::BroadPhaseLayer MOVING(1);
static constexpr uint32_t NUM_LAYERS = 2;
}

class BPLayerInterfaceImpl final : public JPH::BroadPhaseLayerInterface {
public:
    BPLayerInterfaceImpl() {
        mObjectToBroadPhase[Layers::NON_MOVING] = BroadPhaseLayers::NON_MOVING;
        mObjectToBroadPhase[Layers::MOVING] = BroadPhaseLayers::MOVING;
    }
    uint32_t GetNumBroadPhaseLayers() const override { return BroadPhaseLayers::NUM_LAYERS; }
    JPH::BroadPhaseLayer GetBroadPhaseLayer(JPH::ObjectLayer inLayer) const override {
        return mObjectToBroadPhase[inLayer % Layers::NUM_LAYERS];
    }
    const char* GetBroadPhaseLayerName(JPH::BroadPhaseLayer inLayer) const override {
        return inLayer == BroadPhaseLayers::MOVING ? "MOVING" : "NON_MOVING";
    }
private:
    JPH::BroadPhaseLayer mObjectToBroadPhase[Layers::NUM_LAYERS] = {};
};

class ObjectVsBroadPhaseLayerFilterImpl final : public JPH::ObjectVsBroadPhaseLayerFilter {
public:
    bool ShouldCollide(JPH::ObjectLayer inLayer1, JPH::BroadPhaseLayer inLayer2) const override {
        switch (inLayer1) {
            case Layers::NON_MOVING: return inLayer2 == BroadPhaseLayers::MOVING;
            case Layers::MOVING: return true;
            default: return false;
        }
    }
};

class ObjectLayerPairFilterImpl final : public JPH::ObjectLayerPairFilter {
public:
    bool ShouldCollide(JPH::ObjectLayer inLayer1, JPH::ObjectLayer inLayer2) const override {
        if (inLayer1 == Layers::NON_MOVING && inLayer2 == Layers::NON_MOVING) return false;
        return true;
    }
};

} // namespace

#endif // WC_HAS_JOLT

namespace wc {

struct PhysicsWorld::Impl {
#if WC_HAS_JOLT
    JPH::TempAllocatorImpl* tempAllocator = nullptr;
    JPH::JobSystemThreadPool* jobSystem = nullptr;
    BPLayerInterfaceImpl* bpInterface = nullptr;
    ObjectVsBroadPhaseLayerFilterImpl* ovsbpFilter = nullptr;
    ObjectLayerPairFilterImpl* olpFilter = nullptr;
    JPH::PhysicsSystem* physicsSystem = nullptr;
    std::vector<JPH::BodyID> dynamicBodies;
    std::map<uint64_t, float> inverseMass;
    bool initialized = false;
#endif
};

PhysicsWorld::PhysicsWorld() : impl(new Impl()) {}
PhysicsWorld::~PhysicsWorld() { shutdown(); delete impl; }

bool PhysicsWorld::isAvailable() const {
#if WC_HAS_JOLT
    return impl->initialized;
#else
    return false;
#endif
}

bool PhysicsWorld::init() {
#if WC_HAS_JOLT
    JPH::RegisterDefaultAllocator();
    JPH::Factory::sInstance = new JPH::Factory();
    JPH::RegisterTypes();

    impl->tempAllocator = new JPH::TempAllocatorImpl(10 * 1024 * 1024);
#ifdef __EMSCRIPTEN__
    // No worker threads in the single-threaded web build.
    const int numThreads = 0;
#else
    const int numThreads = (int)std::thread::hardware_concurrency();
#endif
    impl->jobSystem = new JPH::JobSystemThreadPool(
        JPH::cMaxPhysicsJobs, JPH::cMaxPhysicsBarriers, numThreads);
    impl->bpInterface = new BPLayerInterfaceImpl();
    impl->ovsbpFilter = new ObjectVsBroadPhaseLayerFilterImpl();
    impl->olpFilter = new ObjectLayerPairFilterImpl();
    impl->physicsSystem = new JPH::PhysicsSystem();
    impl->physicsSystem->Init(1024, 0, 1024, 1024,
        *impl->bpInterface, *impl->ovsbpFilter, *impl->olpFilter);
    impl->physicsSystem->SetGravity(JPH::Vec3(0, 0, 0));
    impl->initialized = true;
    return true;
#else
    return false;
#endif
}

void PhysicsWorld::shutdown() {
#if WC_HAS_JOLT
    if (!impl->initialized) return;
    delete impl->physicsSystem; impl->physicsSystem = nullptr;
    delete impl->olpFilter; impl->olpFilter = nullptr;
    delete impl->ovsbpFilter; impl->ovsbpFilter = nullptr;
    delete impl->bpInterface; impl->bpInterface = nullptr;
    delete impl->jobSystem; impl->jobSystem = nullptr;
    delete impl->tempAllocator; impl->tempAllocator = nullptr;
    delete JPH::Factory::sInstance; JPH::Factory::sInstance = nullptr;
    JPH::UnregisterTypes();
    impl->initialized = false;
#endif
}

void PhysicsWorld::addPlanet(float radius) {
#if WC_HAS_JOLT
    if (!impl->initialized) return;
    JPH::BodyInterface& bi = impl->physicsSystem->GetBodyInterface();
    JPH::SphereShape* shape = new JPH::SphereShape(radius);
    JPH::BodyCreationSettings bcs(shape, JPH::RVec3(0, 0, 0),
        JPH::Quat::sIdentity(), JPH::EMotionType::Static, Layers::NON_MOVING);
    JPH::Body* body = bi.CreateBody(bcs);
    bi.AddBody(body->GetID(), JPH::EActivation::DontActivate);
#endif
}

uint64_t PhysicsWorld::addStaticBox(float x, float y, float z, float hx, float hy, float hz) {
#if WC_HAS_JOLT
    if (!impl->initialized) return 0;
    JPH::BodyInterface& bi = impl->physicsSystem->GetBodyInterface();
    JPH::BoxShape* shape = new JPH::BoxShape(JPH::Vec3(hx, hy, hz));
    JPH::BodyCreationSettings bcs(shape, JPH::RVec3(x, y, z),
        JPH::Quat::sIdentity(), JPH::EMotionType::Static, Layers::NON_MOVING);
    JPH::Body* body = bi.CreateBody(bcs);
    bi.AddBody(body->GetID(), JPH::EActivation::DontActivate);
    return body->GetID().GetIndexAndSequenceNumber();
#else
    return 0;
#endif
}

uint64_t PhysicsWorld::addDynamicBox(float x, float y, float z, float hx, float hy, float hz) {
#if WC_HAS_JOLT
    if (!impl->initialized) return 0;
    JPH::BodyInterface& bi = impl->physicsSystem->GetBodyInterface();
    JPH::BoxShape* shape = new JPH::BoxShape(JPH::Vec3(hx, hy, hz));
    JPH::BodyCreationSettings bcs(shape, JPH::RVec3(x, y, z),
        JPH::Quat::sIdentity(), JPH::EMotionType::Dynamic, Layers::MOVING);
    bcs.mRestitution = 0.0f;
    bcs.mFriction = 0.8f;
    bcs.mLinearDamping = 0.6f;
    bcs.mAngularDamping = 0.6f;
    JPH::Body* body = bi.CreateBody(bcs);
    bi.AddBody(body->GetID(), JPH::EActivation::Activate);
    uint64_t id = body->GetID().GetIndexAndSequenceNumber();
    impl->dynamicBodies.push_back(body->GetID());
    impl->inverseMass[id] = 1.0f / body->GetMotionProperties()->GetInverseMass();
    return id;
#else
    return 0;
#endif
}

void PhysicsWorld::removeBody(uint64_t id) {
#if WC_HAS_JOLT
    if (!impl->initialized) return;
    JPH::BodyID bid(id);
    JPH::BodyInterface& bi = impl->physicsSystem->GetBodyInterface();
    if (bi.IsAdded(bid)) bi.RemoveBody(bid);
    bi.DestroyBody(bid);
    for (size_t i = 0; i < impl->dynamicBodies.size(); ++i) {
        if (impl->dynamicBodies[i] == bid) { impl->dynamicBodies.erase(impl->dynamicBodies.begin() + i); break; }
    }
    impl->inverseMass.erase(id);
#endif
}

void PhysicsWorld::step(float dt) {
#if WC_HAS_JOLT
    if (!impl->initialized) return;
    JPH::BodyInterface& bi = impl->physicsSystem->GetBodyInterface();
    const float G = 9.81f;
    for (auto &bid : impl->dynamicBodies) {
        if (!bi.IsAdded(bid)) continue;
        if (bi.GetBodyType(bid) != JPH::EBodyType::RigidBody) continue;
        JPH::RVec3 pos = bi.GetPosition(bid);
        auto it = impl->inverseMass.find(bid.GetIndexAndSequenceNumber());
        float invMass = (it != impl->inverseMass.end()) ? it->second : 0.0f;
        float mass = (invMass > 0.0f) ? (1.0f / invMass) : 1.0f;
        JPH::Vec3 dir = JPH::Vec3(pos.GetX(), pos.GetY(), pos.GetZ()) * -1.0f;
        float len = dir.Length();
        if (len > 0.001f) {
            dir = dir / len;
            bi.AddForce(bid, dir * (mass * G));
        }
    }
    impl->physicsSystem->Update(dt, 1, impl->tempAllocator, impl->jobSystem);
#endif
}

bool PhysicsWorld::getPosition(uint64_t id, float& x, float& y, float& z) {
#if WC_HAS_JOLT
    if (!impl->initialized) return false;
    JPH::BodyID bid(id);
    JPH::BodyInterface& bi = impl->physicsSystem->GetBodyInterface();
    if (!bi.IsAdded(bid)) return false;
    JPH::RVec3 pos = bi.GetPosition(bid);
    x = (float)pos.GetX(); y = (float)pos.GetY(); z = (float)pos.GetZ();
    return true;
#else
    return false;
#endif
}

} // namespace wc
