#pragma once

#include <memory>
#include <string>
#include <vector>

class Observed;

class Observer {
public:
    virtual ~Observer();
    virtual void onWarning(const std::string& message) {}
    virtual void onError(const std::string& message) {}
    virtual void onFatalError(const std::string& message) {}

private:
    friend class Observed;

    struct DetachToken {
        Observed* observed = nullptr;
    };

    std::vector<std::weak_ptr<DetachToken>> tokens_;
};

class Observed {
public:
    Observed();
    ~Observed();

    Observed(const Observed&) = delete;
    Observed& operator=(const Observed&) = delete;
    Observed(Observed&&) = delete;
    Observed& operator=(Observed&&) = delete;

    void addObserver(Observer* observer);
    void addObserver(std::weak_ptr<Observer> observer);
    void removeObserver(Observer* observer);

    void warning(const std::string& message) const;
    void error(const std::string& message) const;
    void fatalError(const std::string& message) const;

private:
    void notify(void (Observer::* method)(const std::string&),
        const std::string& message) const;

    std::vector<Observer*> raw_observers_;
    mutable std::vector<std::weak_ptr<Observer>> weak_observers_;
    std::shared_ptr<Observer::DetachToken> token_;
};

class WarningObserver : public Observer {
public:
    void onWarning(const std::string& message) override;
};

class ErrorObserver : public Observer {
public:
    explicit ErrorObserver(const std::string& file_path);
    void onError(const std::string& message) override;

private:
    std::string file_path_;
};

class FatalErrorObserver : public Observer {
public:
    explicit FatalErrorObserver(const std::string& file_path);
    void onFatalError(const std::string& message) override;

private:
    std::string file_path_;
};
