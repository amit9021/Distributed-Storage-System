#ifndef __FRAMEWORK_INTERFACES_HPP
#define __FRAMEWORK_INTERFACES_HPP

namespace dsi
{

class ICommand
{
public:
	virtual ~ICommand() = default;
	virtual void Run() = 0;

}; // class ICommand

template <class KEY>
class ITaskData
{
public:
	virtual ~ITaskData() = default;
	virtual KEY GetKey() const = 0;
	KEY m_key;
}; // class ITaskData


template <class KEY>
class IInputProxy
{
public:
	virtual ~IInputProxy() = default;
	virtual ITaskData<KEY>* GetTaskData() = 0;
}; // class IInputProxy

} // namespace dsi


#endif // __FRAMEWORK_INTERFACES_HPP