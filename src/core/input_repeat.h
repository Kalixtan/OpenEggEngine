#pragma once

#include <algorithm>
#include <vector>

// Retail input update 0x396b4: newly pressed keys form the repeat group;
// a change to that group restarts the delay. Times are in milliseconds.
class InputRepeat {
public:
    std::vector<int> Advance(const std::vector<int>& held, float elapsedMs,
                             float delayMs, float rateMs) {
        m_elapsed += elapsedMs;
        bool changed = held.size() < m_repeating.size();
        for (int key : held)
            if (std::find(m_previous.begin(), m_previous.end(), key) == m_previous.end())
                changed = true;
        if (changed) { m_state = 0; m_elapsed = 0.0f; }
        m_repeating.erase(std::remove_if(m_repeating.begin(), m_repeating.end(),
            [&](int key) { return std::find(held.begin(), held.end(), key) == held.end(); }),
            m_repeating.end());
        bool emit = false;
        if (m_state == 0) {
            m_repeating.clear();
            for (int key : held)
                if (std::find(m_previous.begin(), m_previous.end(), key) == m_previous.end())
                    m_repeating.push_back(key);
            m_state = 1;
            m_elapsed = 0.0f;
            emit = true;
        } else if (m_state == 1 && m_elapsed > delayMs) {
            m_state = 2;
            m_elapsed = 0.0f;
            emit = true;
        } else if (m_state == 2 && m_elapsed > rateMs) {
            m_elapsed = 0.0f;
            emit = true;
        }
        m_previous = held;
        return emit ? m_repeating : std::vector<int>{};
    }
private:
    int m_state = 0;
    float m_elapsed = 0.0f;
    std::vector<int> m_previous;
    std::vector<int> m_repeating;
};
