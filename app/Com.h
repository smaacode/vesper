// Pointeur COM minimal : libère l'objet quand il sort de portée.
#pragma once

#include <unknwn.h>

#include <utility>

template <class T>
class Com {
public:
    Com() = default;
    ~Com() { Reset(); }
    Com(const Com& o) : p_(o.p_) {
        if (p_) p_->AddRef();
    }
    Com(Com&& o) noexcept : p_(o.p_) { o.p_ = nullptr; }
    Com& operator=(Com o) noexcept {
        std::swap(p_, o.p_);
        return *this;
    }
    void Reset() {
        if (p_) p_->Release();
        p_ = nullptr;
    }
    T* Get() const { return p_; }
    T** Out() {
        Reset();
        return &p_;
    }
    T* operator->() const { return p_; }
    explicit operator bool() const { return p_ != nullptr; }
    template <class U>
    bool As(Com<U>& out) const {
        return p_ && SUCCEEDED(p_->QueryInterface(__uuidof(U), reinterpret_cast<void**>(out.Out())));
    }

private:
    T* p_ = nullptr;
};
