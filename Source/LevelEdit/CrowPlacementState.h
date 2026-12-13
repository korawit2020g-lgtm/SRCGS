#pragma once

// Editor-only state. Never serialized into LEV or shared spawn logic.
template<class Point> class CrowPlacementState
{
    bool valid_, pending_, pressed_;
    Point point_;
public:
    CrowPlacementState() : valid_(false), pending_(false), pressed_(false), point_() {}
    void Reset() { valid_ = pending_ = pressed_ = false; }
    void Begin() { pending_ = true; pressed_ = false; }
    void End() { pending_ = false; pressed_ = false; }
    bool Pending() const { return pending_; }
    bool Valid() const { return valid_; }
    const Point& Position() const { return point_; }
    void Press(bool eligible) { pressed_ = eligible; }
    bool Release(bool eligible) { bool pick = pressed_ && eligible; pressed_ = false; return pick; }
    void Pick(bool hit, const Point& point) { valid_ = hit; if (hit) point_ = point; }
    bool Apply(Point& target) const
    {
        if (!pending_ || !valid_) return false;
        target = point_; return true;
    }
};
