#pragma once

#include <Geode/Geode.hpp>
#include <Geode/binding/GameObject.hpp>
#include <vector>

namespace olver::solver {

// Immutable per-frame description of a level object. Keep raw object IDs:
// assigning semantic meaning to every ID requires a versioned object catalog.
struct ScannedObject {
    int uniqueID = -1;
    int objectID = 0;
    float left = 0.f;
    float bottom = 0.f;
    float right = 0.f;
    float top = 0.f;
    float x = 0.f;
    float y = 0.f;
    bool disabled = false;
    bool moving = false;
};

struct LevelSnapshot {
    std::vector<ScannedObject> objects;
    std::size_t activeObjects = 0;
    std::size_t movingObjects = 0;
};

// Reads the live PlayLayer object array but stores values, never borrowed
// GameObject pointers. The snapshot is valid independently of object lifetime
// until the next capture. This is an observation layer, not a full mechanic
// classifier: triggers and portals retain their raw object IDs.
class LevelScanner {
public:
    void captureInto(LevelSnapshot& snapshot, cocos2d::CCArray* objects) const {
        // Reuse vector capacity across frames; the bot can scan the same level
        // hundreds of times per second while searching.
        snapshot.objects.clear();
        snapshot.activeObjects = 0;
        snapshot.movingObjects = 0;
        if (!objects) return;

        if (snapshot.objects.capacity() < objects->count()) {
            snapshot.objects.reserve(objects->count());
        }
        for (unsigned int i = 0; i < objects->count(); ++i) {
            auto object = static_cast<GameObject*>(objects->objectAtIndex(i));
            if (!object) continue;

            auto const rect = object->getObjectRect();
            auto const position = object->getPosition();
            auto const lastPosition = object->getLastPosition();
            const bool moving = ccpDistance(position, lastPosition) > 0.5f;
            const bool disabled = object->m_isDisabled;

            ScannedObject record;
            record.uniqueID = object->m_uniqueID;
            record.objectID = object->m_objectID;
            record.left = rect.getMinX();
            record.bottom = rect.getMinY();
            record.right = rect.getMaxX();
            record.top = rect.getMaxY();
            record.x = position.x;
            record.y = position.y;
            record.disabled = disabled;
            record.moving = moving;
            snapshot.objects.push_back(record);

            if (!disabled) {
                ++snapshot.activeObjects;
                if (moving) ++snapshot.movingObjects;
            }
        }
    }

    LevelSnapshot capture(cocos2d::CCArray* objects) const {
        LevelSnapshot snapshot;
        captureInto(snapshot, objects);
        return snapshot;
    }
};

} // namespace olver::solver
