#pragma once
#include "LayerCollision.h"
#include "SimpleCollision.h"
#include <float.h>

// Movement only: a starting point inside the body margin is not itself a wall
// crossing. Retry locally, never carry a shrunken radius into a later click.
namespace gsmovecollision {
inline bool FinitePoint(const D3DXVECTOR3& point) {
    return _finite(point.x) && _finite(point.y) && _finite(point.z);
}
inline SIMPLE_COLLISION_RESULT CheckObject(SimpleCollisionBase* collision,
    const D3DXVECTOR3& start, const D3DXVECTOR3& end, float bodyOffset) {
    if (!collision || !FinitePoint(start) || !FinitePoint(end) ||
        !_finite(bodyOffset) || bodyOffset < 0.0f) return COLL_TRUE;
    float offset=bodyOffset;
    for (unsigned retry=0;retry<=4;++retry) {
        const SIMPLE_COLLISION_RESULT result=collision->IsCollision(start,end,offset);
        if (result!=COLL_TRUE_START_IN) return result;
        // Exact wall-start never turns into permission just because retries end.
        if (retry==4 || offset<=0.0005f) return COLL_TRUE_START_IN;
        offset*=0.1f;
    }
    return COLL_TRUE_START_IN;
}
inline SIMPLE_COLLISION_RESULT CheckLayer(const LayerCollision* layer,
    const D3DXVECTOR3& start, const D3DXVECTOR3& end, float bodyOffset) {
    if (!layer) return COLL_TRUE;
    if (!layer->IsActiveLayer()) return COLL_FALSE;
    SIMPLE_COLLISION_RESULT result=COLL_FALSE;
    const std::vector<boost::shared_ptr<SimpleCollisionBase>>& objects=layer->GetvecSimpleCollision();
    for (size_t i=0;i<objects.size();++i) {
        // Each obstacle keeps its full body margin unless its own start is inside.
        const SIMPLE_COLLISION_RESULT checked=CheckObject(objects[i].get(),start,end,bodyOffset);
        if (checked==COLL_TRUE) return COLL_TRUE;
        if (checked==COLL_TRUE_START_IN) result=COLL_TRUE_START_IN;
    }
    return result;
}
inline SIMPLE_COLLISION_RESULT Check(
    const std::vector<boost::shared_ptr<LayerCollision>>& layers,
    const D3DXVECTOR3& start, const D3DXVECTOR3& end, float bodyOffset=5.0f) {
    if (!FinitePoint(start) || !FinitePoint(end) ||
        !_finite(bodyOffset) || bodyOffset<0.0f) return COLL_TRUE;
    SIMPLE_COLLISION_RESULT result=COLL_FALSE;
    for (size_t i=0;i<layers.size();++i) {
        const SIMPLE_COLLISION_RESULT checked=CheckLayer(layers[i].get(),start,end,bodyOffset);
        if (checked==COLL_TRUE) return COLL_TRUE;
        if (checked==COLL_TRUE_START_IN) result=COLL_TRUE_START_IN;
    }
    return result;
}
}
