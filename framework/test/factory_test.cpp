#include "factory.hpp"
#include <iostream>

class IProduct
{
public:


        virtual void PrintObj() = 0;
};

class ReadImp : public IProduct
{
public:

        void PrintObj() { std::cout << "this us read\n"; }
};

class WriteImp : public IProduct
{
public:
        void PrintObj() { std::cout << "this us Write\n"; }
};


class ICreator
{
public:
        virtual std::function<IProduct* ()> CreateObj() = 0;
};

class ReadCreate : public ICreator
{
public:
        std::function<IProduct* ()>  CreateObj() { return []() {return new ReadImp(); }; }
};

class WriteCreate : public ICreator
{
public:
        std::function<IProduct* ()> CreateObj() { return []() {return new WriteImp;}; }
};


int main()
{
        using namespace dsi;

        Factory<std::string, IProduct> fct;

        ReadCreate readCreate;
        WriteCreate writeCreate;

        fct.Add("read", readCreate.CreateObj());
        fct.Add("write", writeCreate.CreateObj());

        std::shared_ptr<IProduct> read = fct.Create("read");
        std::shared_ptr<IProduct>  write = fct.Create("write");

        read->PrintObj();
        write->PrintObj();





        return 0;
}
