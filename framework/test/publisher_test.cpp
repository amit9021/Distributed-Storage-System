#include "publisher.hpp"
#include <iostream>
#include <string>

namespace dsi
{

class ControlWindow : public ISubscriber<std::string>
{
public:
        ControlWindow(Publisher<std::string>* pub);
        ~ControlWindow() {}
        void OnDeathFunction() override;

private:
        void Update(const std::string& notification) { std::cout << notification << " Control notifyd" << std::endl; }
};

ControlWindow::ControlWindow(Publisher<std::string>* pub) :ISubscriber<std::string>(pub)
{

}

void ControlWindow::OnDeathFunction()
{
        std::cout << "Control: on death func" << std::endl;
}

class DataWindow : public ISubscriber<std::string>
{
public:
        DataWindow(Publisher<std::string>* pub);
        ~DataWindow() {}
        void OnDeathFunction() override;

private:
        void Update(const std::string& notification) { std::cout << notification << " Data notifyd" << std::endl; }
};

DataWindow::DataWindow(Publisher<std::string>* pub) :ISubscriber<std::string>(pub)
{

}

void DataWindow::OnDeathFunction()
{
        std::cout << "Data: on death func" << std::endl;
}

class ViewWindow : public ISubscriber<std::string>
{
public:
        ViewWindow(Publisher<std::string>* pub);
        ~ViewWindow() {}
        void OnDeathFunction() override;

private:
        void Update(const std::string& notification) { std::cout << notification << " View notifyd" << std::endl; }
};

ViewWindow::ViewWindow(Publisher<std::string>* pub) :ISubscriber<std::string>(pub)
{

}

void ViewWindow::OnDeathFunction()
{
        std::cout << "view: on death func" << std::endl;
}

}; // namespace dsi

int main()
{
        using namespace dsi;
        Publisher<std::string>* publisher = new Publisher<std::string>;
        ISubscriber<std::string>* data = new DataWindow(publisher);
        ISubscriber<std::string>* view = new ViewWindow(publisher);
        ISubscriber<std::string>* control = new ControlWindow(publisher);

        publisher->Subscribe(data);
        publisher->Subscribe(view);
        publisher->Subscribe(control);

        publisher->Notify("Publisher notifying - ");


        delete data;
        delete view;
        delete control;

        delete publisher;



        // publisher->Notify("note - should not presented");

}