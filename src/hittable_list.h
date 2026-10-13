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

private:
    std::vector<std::shared_ptr<Hittable>> objects_;
};

}  // namespace prism
