#pragma once
#include <list>
#include <functional>
#include "api/observers/IGameObserver.h"


namespace CatanGame {
    class ObserverNotifier {
    public:
        void AddObserver(IGameObserver* observer);
        void RemoveObserver(IGameObserver* observer);

        template<typename Method, typename ... Args>
        void Notify(Method method, const Args&... args) const {
            const auto snapshot = m_observers;

            for (IGameObserver* observer : snapshot) {
                if (!Contains(observer)) continue;
                std::invoke(method, observer, args...);
            }
        }

    private:
        std::list<IGameObserver*> m_observers;

        bool Contains(IGameObserver* observer) const;
    };
} // CatanGame
