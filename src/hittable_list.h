#pragma once
#include <memory>
#include <vector>

#include "hittable.h"

namespace prism {

class HittableList : public Hittable {
public:
    void add(std::shared_ptr<Hittable> object) { objects_.push_back(std::move(object)); }
    void clear() { objects_.clear(); }
    size_t size() const { return objects_.size(); }

    bool hit(const Ray& r, Interval t_range, HitRecord& rec) const override {
        HitRecord tmp;
        bool any = false;
        double closest = t_range.max;
        for (const auto& o : objects_) {
            if (o->hit(r, Interval(t_range.min, closest), tmp)) {
                any = true;
                closest = tmp.t;
                rec = tmp;
            }
        }
        return any;
    }

    /// Bounded only if every child is bounded.
    bool bounding_box(AABB& box) const override {
        AABB out;
        for (const auto& o : objects_) {
            AABB b;
            if (!o->bounding_box(b)) return false;
            out.expand(b);
        }
        box = out;
        return !objects_.empty();
    }

    const std::vector<std::shared_ptr<Hittable>>& objects() const { return objects_; }

private:
    std::vector<std::shared_ptr<Hittable>> objects_;
};

}  // namespace prism
