#include "ObserverNotifier.h"

namespace CatanGame {
    void ObserverNotifier::AddObserver(IGameObserver* observer) {
        if (observer == nullptr || Contains(observer)) return;
        m_observers.push_back(observer);
    }
    void ObserverNotifier::RemoveObserver(IGameObserver* observer) {
        m_observers.remove(observer);
    }

    bool ObserverNotifier::Contains(IGameObserver *observer) const {
        for (IGameObserver* o : m_observers) {
            if (o == observer) return true;
        }
        return false;
    }
} // CatanGame