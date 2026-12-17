namespace RHI
{
	class IDevice
	{
	public:
		virtual ~IDevice() = default;
		virtual bool Initialize() = 0;
	private:
	};
}