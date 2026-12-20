#include "log_observer.h"

#include <algorithm>
#include <fstream>
#include <iostream>
#include <utility>

Observer::~Observer() {
    auto tokens = std::move(tokens_);
    for (const auto& weak_tok : tokens) {
        if (auto tok = weak_tok.lock()) {
            if (tok->observed) {
                tok->observed->removeObserver(this);
            }
        }
    }
}

Observed::Observed()
    : token_(std::make_shared<Observer::DetachToken>()) {
    token_->observed = this;
}

Observed::~Observed() {
    if (token_) {
        token_->observed = nullptr;
    }
}

void Observed::addObserver(Observer* observer) {
    if (!observer) {
        return;
    }
    auto it = std::find(raw_observers_.begin(), raw_observers_.end(), observer);
    if (it == raw_observers_.end()) {
        raw_observers_.push_back(observer);
        observer->tokens_.push_back(token_);
    }
}

void Observed::addObserver(std::weak_ptr<Observer> observer) {
    if (observer.expired()) {
        return;
    }
    weak_observers_.push_back(std::move(observer));
}

void Observed::removeObserver(Observer* observer) {
    auto it = std::find(raw_observers_.begin(), raw_observers_.end(), observer);
    if (it != raw_observers_.end()) {
        raw_observers_.erase(it);
    }

    auto weak_it = std::remove_if(
        weak_observers_.begin(),
        weak_observers_.end(),
        [observer](const std::weak_ptr<Observer>& weak_obs) {
            auto shared = weak_obs.lock();
            return !shared || shared.get() == observer;
        }
    );
    weak_observers_.erase(weak_it, weak_observers_.end());
}

void Observed::notify(void (Observer::* method)(const std::string&),
    const std::string& message) const {
    std::vector<std::shared_ptr<Observer>> alive_weak;
    for (auto it = weak_observers_.begin(); it != weak_observers_.end();) {
        if (auto shared = it->lock()) {
            alive_weak.push_back(std::move(shared));
            ++it;
        }
        else {
            it = weak_observers_.erase(it);
        }
    }

    for (const auto& observer : alive_weak) {
        (observer.get()->*method)(message);
    }

    auto raw_copy = raw_observers_;
    for (Observer* observer : raw_copy) {
        if (std::find(raw_observers_.begin(), raw_observers_.end(), observer) != raw_observers_.end()) {
            (observer->*method)(message);
        }
    }
}

void Observed::warning(const std::string& message) const {
    notify(&Observer::onWarning, message);
}

void Observed::error(const std::string& message) const {
    notify(&Observer::onError, message);
}

void Observed::fatalError(const std::string& message) const {
    notify(&Observer::onFatalError, message);
}

void WarningObserver::onWarning(const std::string& message) {
    std::cout << message << std::endl;
}

ErrorObserver::ErrorObserver(const std::string& file_path)
    : file_path_(file_path) {
}

void ErrorObserver::onError(const std::string& message) {
    std::ofstream out(file_path_, std::ios::app);
    if (out.is_open()) {
        out << message << std::endl;
    }
}

FatalErrorObserver::FatalErrorObserver(const std::string& file_path)
    : file_path_(file_path) {
}

void FatalErrorObserver::onFatalError(const std::string& message) {
    std::cout << message << std::endl;
    std::ofstream out(file_path_, std::ios::app);
    if (out.is_open()) {
        out << message << std::endl;
    }
}