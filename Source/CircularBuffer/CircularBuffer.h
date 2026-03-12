#pragma once
#include<cstring>
#include<thread>
#include<mutex>
#include<queue>
#include<exception>
#include<fstream>
#include<atomic>
#include<condition_variable>

template<typename T> class CircularBuffer
{
public:
	CircularBuffer();
	~CircularBuffer();

	bool   Init(size_t elementCount);

	/*!
		PUSH操作，返回成功PUSH进缓冲区的数据对象个数。
	*/
	size_t Push(T *pElementArray, size_t elementCount);

	/*!
		某些场合下要求PUSH的元素不能被拆散，必须单次完成。此时使用TryPush函数。
		成功则所有元素被放入缓冲区，失败则没有任何一个元素被存入缓冲区。
	*/
	bool   TryPush(T *pElementArray, size_t elementCount);
	size_t Read(T *pElementArray, size_t elementCount);
	size_t Pop(size_t Size);

	/*!
		从缓存中读取并释放多个对象，返回值为实际读取和释放对象个数。
	*/
	size_t ReadAndPop(T *pElementArray, size_t elementCount);

	/*!
		读取缓存中元素个数。
	*/
	size_t GetDataSize();

	/*!
		是否为空。
	*/
	bool   Empty() { return (this->GetDataSize() == 0); };

	/*!
		获取剩余空间可放置元素个数。
	*/
	size_t GetFreeSize();
	size_t GetUsedSize();
	size_t GetBufferSize() { return this->bufSize; };
	void   Reset();
	void   Print(const char *fileName);

	T &    Front() { return this->buf[this->tailIndex]; };

	void   WaitUntil(unsigned int msDelay) {
		std::unique_lock<std::mutex> umtxOwn(this->own);
		this->cv.wait_for(umtxOwn, std::chrono::milliseconds(msDelay));
	}
private:
	std::atomic<size_t>  headIndex;   // 头指针偏移
	std::atomic<size_t>  tailIndex;   // 尾指针偏移

	T              *buf;         // 缓冲区
	size_t          bufSize;
	std::mutex      producer;    // 生产者互斥访问
	std::mutex      consumer;    // 消费者互斥访问
	std::mutex      buffmutex; 
	// 用条件变量唤醒线程
	std::condition_variable     cv;   // 条件变量
	std::mutex                  own;  // 占有锁

	// 记录缓冲区工作过程中可用空间的最小值，以判断缓冲空间大小是否合适
	size_t          miniFree;
};

template<typename T> CircularBuffer<T>::CircularBuffer()
{
	this->headIndex = 0;
	this->tailIndex = 0;
	this->bufSize = 0;
	this->buf = nullptr;
	this->miniFree = (size_t)(-1);
}

template<typename T> CircularBuffer<T>::~CircularBuffer()
{
	this->headIndex = 0;
	this->tailIndex = 0;
	if (this->buf != nullptr) {
		free(this->buf);
		this->buf = nullptr;
		this->bufSize = 0;
	}
}

template<typename T> bool CircularBuffer<T>::Init(size_t elementCount)
{
	// 实际能够缓存数量比申请数量少1个
	// 当用户申请数量比较少时可能会对程序运行有影响，补一个
	// 当用户申请数量比较大时，少一个基本不影响程序正常工作
	if (elementCount < 256) {
		elementCount++;
	}

	if (this->buf != nullptr) {
		free(this->buf);
		this->buf = nullptr;
		this->bufSize = 0;
	}

	this->headIndex = 0;
	this->tailIndex = 0;

	if (elementCount == 0) {
		this->buf = nullptr;
		return true;
	}

	this->buf = (T *)malloc(elementCount * sizeof(T));
	if (buf == nullptr) {
		return false;
	}

	memset(this->buf, 0, elementCount* sizeof(T));
	this->bufSize = elementCount;
	return true;
}
#if 0 
template<typename T> size_t CircularBuffer<T>::Push(T *pElementArray, size_t elementCount)
{
	if (!pElementArray || elementCount == 0)
		return 0;
	std::unique_lock<std::mutex> umtxQueue(this->buffmutex); // 互斥锁
	size_t temHead = this->headIndex;
	size_t temTail = this->tailIndex;
	size_t freeSize = 0;
	if (temTail > temHead)
		freeSize = temTail - temHead - 1;//剩余空间
	else
		freeSize = this->bufSize - temHead + temTail - 1;
	if (freeSize == 0)
		return 0;//缓冲区满

	size_t head2end = this->bufSize - temHead;				

	//剩余空间小于需要拷贝长度时，只拷贝剩余空间长度
	size_t cpSize = (freeSize < elementCount) ? freeSize : elementCount;

	if (cpSize <= head2end) {
		memcpy(this->buf + temHead, pElementArray, cpSize*sizeof(T));
	}
	else {
		memcpy(this->buf + temHead, pElementArray, head2end*sizeof(T));
		memcpy(this->buf, &(pElementArray[head2end]), (cpSize - head2end)*sizeof(T));
	}

	this->headIndex = (temHead + cpSize) % this->bufSize;
	this->cv.notify_one();

	if (this->miniFree > freeSize-cpSize)
		this->miniFree = freeSize - cpSize;
	return cpSize;
}
#else
template<typename T> size_t CircularBuffer<T>::Push(T *pElementArray, size_t elementCount)
{
	if (!pElementArray || elementCount == 0)
		return 0;
	std::unique_lock<std::mutex> lock(this->buffmutex); // 互斥锁
	size_t temHead = this->headIndex;
	size_t temTail = this->tailIndex;
	size_t freeSize = 0;
	size_t data_size = (this->bufSize + temHead - temTail) % this->bufSize;
	const std::chrono::milliseconds timeout(100);
	//计算剩余空间
	freeSize = this->bufSize - data_size;
	if (freeSize == 0)
	{
		printf("push freeSize==0 error\n");
		return 0;
	}
	if (freeSize < elementCount)
	{
		//没有足够空间
		bool conditionMet = false;
		auto startTime = std::chrono::steady_clock::now();
		while (!conditionMet)
		{
			//计算剩余时间
			auto currentTime = std::chrono::steady_clock::now();
			auto elapsed = std::chrono::duration_cast<std::chrono::milliseconds>(currentTime - startTime);
			if (elapsed >= timeout)
			{
				//超时,检查当前空间
				freeSize = this->bufSize - data_size;
				if (freeSize < elementCount)//仍然不够
				{
					//printf("push freeSize < elementCount error\n");
					return 0;
				}
				break; //空间够
			}
			//计算剩余等待时间
			auto reamining = timeout - elapsed;
			//等待条件变量
			if (cv.wait_for(lock, reamining) == std::cv_status::timeout)
			{
				//超时,检查当前空间
				freeSize = this->bufSize - data_size;
				if (freeSize < elementCount)//仍然不够
				{
					//printf("push freeSize < elementCount timeout error\n");
					return 0;
				}
				break; //空间够
			}
			//被唤醒，检查条件
			freeSize = this->bufSize - data_size;
			if (freeSize >= elementCount)
			{
				conditionMet = true;
			}
		}
	}
	freeSize = this->bufSize - data_size;
	size_t head2end = this->bufSize - temHead;
	//剩余空间小于需要拷贝长度时，只拷贝剩余空间长度
	size_t cpSize = (elementCount < freeSize) ? elementCount : freeSize;
	if (cpSize == 0)
	{
		printf("push cpSize == 0 error\n");
		return 0;
	}
	if (cpSize <= head2end) {
		memcpy(this->buf + temHead, pElementArray, cpSize*sizeof(T));
	}
	else {
		memcpy(this->buf + temHead, pElementArray, head2end*sizeof(T));
		memcpy(this->buf, &(pElementArray[head2end]), (cpSize - head2end)*sizeof(T));
	}

	this->headIndex = (temHead + cpSize) % this->bufSize;
	this->cv.notify_one();
	return cpSize;
}
#endif
template<typename T> bool CircularBuffer<T>::TryPush(T *pElementArray, size_t elementCount)
{
	std::unique_lock<std::mutex> umtxQueue(this->buffmutex); // 互斥锁

	if (GetFreeSize() < elementCount) {
		this->cv.notify_one();
		return false;
	}

	size_t temHead = this->headIndex;
	size_t temTail = this->tailIndex;

	size_t freeSize = (this->bufSize + (temTail - 1) - temHead) % this->bufSize;
	size_t head2end = this->bufSize - temHead;

	if (freeSize < this->miniFree)this->miniFree = freeSize;

	size_t cpSize = (std::min)(freeSize, elementCount);

	if (cpSize <= head2end) {
		memcpy(this->buf + temHead, pElementArray, cpSize);
	}
	else {
		memcpy(this->buf + temHead, pElementArray, head2end);
		memcpy(this->buf, &(pElementArray[head2end]), (cpSize - head2end));
	}

	this->headIndex = (temHead + cpSize) % this->bufSize;
	this->cv.notify_one();
	return true;
}

template<typename T> size_t CircularBuffer<T>::Read(T *pElementArray, size_t elementCount)
{
	if (!pElementArray || elementCount == 0)
		return 0;
	std::unique_lock<std::mutex> umtxQueue(this->buffmutex); // 互斥锁
	size_t temHead = this->headIndex;
	size_t temTail = this->tailIndex;

	size_t dataSize = (temHead >= temTail) ? (temHead - temTail) : (this->bufSize - temTail + temHead);//计算已有数据量
	size_t cpSize = (dataSize < elementCount) ? dataSize : elementCount;
	if (cpSize == 0)
		return 0;

	size_t tail2end = this->bufSize - temTail;
	if (cpSize <= tail2end)
	{
		//printf("Dest:%p Src:%p Src_end:%p size%d\n", pElementArray, this->buf + temTail, this->buf + bufSize, cpSize);
		memcpy(pElementArray, this->buf + temTail, cpSize*sizeof(T));
	}
	else
	{
		memcpy(pElementArray, this->buf + temTail, tail2end*sizeof(T));
		memcpy(pElementArray + tail2end, this->buf, (cpSize - tail2end)*sizeof(T));
	}
	return cpSize;
}

template<typename T> size_t CircularBuffer<T>::Pop(size_t elementCount)
{
	std::unique_lock<std::mutex> umtxQueue(this->buffmutex); // 互斥锁
	size_t temHead = this->headIndex;
	size_t temTail = this->tailIndex;

	size_t popSize = (std::min)(((this->bufSize + temHead - temTail) % this->bufSize), elementCount);

	this->tailIndex = (temTail + popSize) % this->bufSize;

	return popSize;
}
#if 0
template<typename T> size_t CircularBuffer<T>::ReadAndPop(T *pElementArray, size_t elementCount)
{
	if (!pElementArray || elementCount == 0)
		return 0;
	std::unique_lock<std::mutex> umtxQueue(this->buffmutex); // 互斥锁
	size_t temHead = this->headIndex;
	size_t temTail = this->tailIndex;

	size_t dataSize = (temHead >= temTail) ? (temHead - temTail) : (this->bufSize - temTail + temHead);//计算已有数据量
	size_t cpSize = (dataSize < elementCount) ? dataSize : elementCount;
	if (cpSize == 0)
		return 0;

	size_t tail2end = this->bufSize - temTail;
	if (cpSize <= tail2end) 
	{
		//printf("Dest:%p Src:%p Src_end:%p size%d\n", pElementArray, this->buf + temTail, this->buf + bufSize, cpSize);
		memcpy(pElementArray, this->buf + temTail, cpSize*sizeof(T));
	}
	else 
	{
		memcpy(pElementArray, this->buf + temTail, tail2end*sizeof(T));
		memcpy(pElementArray+tail2end, this->buf, (cpSize - tail2end)*sizeof(T));
	}

	this->tailIndex = (temTail + cpSize) % this->bufSize;

	return cpSize;
}
#else
template<typename T> size_t CircularBuffer<T>::ReadAndPop(T *pElementArray, size_t elementCount)
{
	std::unique_lock<std::mutex> lock(this->buffmutex); // 互斥锁
	size_t dataSize = (this->bufSize + this->headIndex - this->tailIndex) % this->bufSize;
	const std::chrono::milliseconds timeout(100);
	if (dataSize < elementCount)
	{
		//没有足够空间
		bool conditionMet = false;
		auto startTime = std::chrono::steady_clock::now();
		while (!conditionMet)
		{
			//计算剩余时间
			auto currentTime = std::chrono::steady_clock::now();
			auto elapsed = std::chrono::duration_cast<std::chrono::milliseconds>(currentTime - startTime);
			if (elapsed >= timeout)
			{
				//超时,检查当前数据量
				dataSize = (this->bufSize + this->headIndex - this->tailIndex) % this->bufSize;
				if (dataSize < elementCount)//仍然不够
					return 0;
				break; //数据够
			}
			//计算剩余等待时间
			auto reamining = timeout - elapsed;
			//等待条件变量
			if (cv.wait_for(lock, reamining) == std::cv_status::timeout)
			{
				//等待超时，检查数据量
				dataSize = (this->bufSize + this->headIndex - this->tailIndex) % this->bufSize;
				if (dataSize < elementCount)//仍然不够
					return 0;
				break; //数据够
			}
			//被唤醒，检查条件
			dataSize = (this->bufSize + this->headIndex - this->tailIndex) % this->bufSize;
			if (dataSize >= elementCount)
			{
				conditionMet = true;
			}
		}
	}


	size_t temHead = this->headIndex;
	size_t temTail = this->tailIndex;
	dataSize = (this->bufSize + temHead - temTail) % this->bufSize;
	size_t tail2end = this->bufSize - temTail;

	size_t cpSize = (std::min)(dataSize, elementCount);
	if (cpSize == 0)
		return 0;

	if (cpSize <= tail2end) {
		memcpy(pElementArray, this->buf + temTail, cpSize);
		//std::copy(this->buf + temTail, this->buf + temTail + cpSize, pElementArray);
	}
	else {
		memcpy(pElementArray, this->buf + temTail, tail2end);
		memcpy(&pElementArray[tail2end], this->buf, (cpSize - tail2end));
		//std::copy(this->buf + temTail, this->buf + bufSize, pElementArray);
		//std::copy(this->buf, this->buf + (cpSize - tail2end), pElementArray + tail2end);
	}

	this->tailIndex = (temTail + cpSize) % this->bufSize;

	return cpSize;
}
#endif
template<typename T> size_t CircularBuffer<T>::GetDataSize()
{
	size_t temHead = this->headIndex;
	size_t temTail = this->tailIndex;

	return ((this->bufSize + temHead - temTail) % this->bufSize);
}

template<typename T> size_t CircularBuffer<T>::GetFreeSize()
{
	if (this->headIndex == this->tailIndex)
	{
		return this->bufSize - 1;
	}
	else if (this->headIndex < this->tailIndex)
	{
		return this->tailIndex - this->headIndex - 1;
	}
	else
	{
		return this->bufSize - this->headIndex + this->tailIndex - 1;
	}
}

template<typename T> size_t CircularBuffer<T>::GetUsedSize()
{
	if (this->headIndex == this->tailIndex)
	{
		return 0;
	}
	else if (this->headIndex > this->tailIndex)
	{
		return this->headIndex - this->tailIndex;
	}
	else
	{
		return this->bufSize - this->tailIndex + this->headIndex;
	}
}

template<typename T> void CircularBuffer<T>::Reset()
{
	std::unique_lock<std::mutex> umtxProducer(this->producer); // 互斥锁
	std::unique_lock<std::mutex> umtxConsumer(this->consumer); // 互斥锁
	size_t temHead = this->headIndex;
	this->tailIndex = temHead;
}

template<typename T> void CircularBuffer<T>::Print(const char *fileName)
{
	// 调试内存打印
	std::fstream memfs(fileName);
	if (!memfs.is_open()) {
		return;
	}

	memfs.write((const char *)this->buf, this->bufSize * sizeof(T));
	memfs.close();
	return;
}

/*!
	变长数据包环形缓冲区模版，通常变长数据包由一个定长的Header Block(HB)和一个变长的Data Block(DB)组成。
	通常HB包含DB的长度信息，sizeof(HB)是比较小的。DB的长度可能很小也可能很大。
*/
template<typename HB> class VarLenCirBuf
{

public:
	VarLenCirBuf();
	~VarLenCirBuf();

	bool   Init(size_t maxDataCount, size_t maxHeaderCount = 4096);
	bool   TryPush(HB header, void * data);
	bool   ReadAndPop(HB &header, void * data, size_t &len);
	size_t Pop();
	bool   Read(HB &header, void * data, size_t &len);
	size_t Size();
	bool   Test(size_t hcnt, size_t dcnt);   // 测试当前是否能容纳指定个数的数据包
	bool   Empty() { return this->Size() == 0; };
	HB    &Front() { return hbuf.Front(); };
private:
	/*!
		GetDataLength 从Header Block中获取此包对应的数据字节长度。
		没有size方法的元素需要在实际对象生成时对此函数特例化。
	*/
	size_t                GetDataLength(const HB &header) { return header.size; };

	CircularBuffer<char>  cbuf;
	CircularBuffer<HB>    hbuf;
	std::mutex            producer;    // 生产者互斥访问
	std::mutex            consumer;    // 消费者互斥访问
};

template<typename HB> VarLenCirBuf<HB>::VarLenCirBuf()
{
}

template<typename HB> VarLenCirBuf<HB>::~VarLenCirBuf()
{
	std::unique_lock<std::mutex> umtxProducer(this->producer);
	std::unique_lock<std::mutex> umtxConsumer(this->consumer);
}

template<typename HB> bool VarLenCirBuf<HB>::Init(size_t maxDataCount, size_t maxHeaderCount)
{
	if (!cbuf.Init(maxDataCount)) {
		return false;
	}

	if (!hbuf.Init(maxHeaderCount)) {
		cbuf.Init(0);
		return false;
	}

	return true;
}

template<typename HB> bool   VarLenCirBuf<HB>::TryPush(HB header, void * data)
{
	std::unique_lock<std::mutex> umtxProducer(this->producer);

	size_t len = this->GetDataLength(header);
	if ((this->cbuf.GetFreeSize() < len) || (this->hbuf.GetFreeSize() == 0))
		return false;

	if (!this->cbuf.TryPush((char*)data, len))
		return false;

	if (!this->hbuf.TryPush(&header, 1)) {
		throw std::runtime_error("Fatal Error: VarLenCirBuf Corrupted!");
	}

	return true;
}

template<typename HB> bool   VarLenCirBuf<HB>::ReadAndPop(HB &header, void * data, size_t &len)
{
	std::unique_lock<std::mutex> umtxConsumer(this->consumer);
	if (this->hbuf.Empty() || this->cbuf.Empty())
		return false;

	this->hbuf.Read(&header, 1);
	if (len < this->GetDataLength(header)) {
		len = this->GetDataLength(header);
		return false;
	}
	len = this->GetDataLength(header);

	if (len > this->cbuf.GetDataSize())
		throw std::runtime_error("Fatal Error: VarLenCirBuf Corrupted!");

	this->cbuf.Read((char*)data, len);

	this->cbuf.Pop(len);
	this->hbuf.Pop(1);

	return true;
}

template<typename HB> size_t VarLenCirBuf<HB>::Pop()
{
	HB header;
	size_t len = 0;
	std::unique_lock<std::mutex> umtxConsumer(this->consumer);

	if (this->hbuf.Empty() || this->cbuf.Empty())
		return len;

	this->hbuf.Read(&header, 1);
	len = this->GetDataLength(header);
	if (len > this->cbuf.GetDataSize())
		throw std::runtime_error("Fatal Error: VarLenCirBuf Corrupted!");

	this->cbuf.Pop(len);
	this->hbuf.Pop(1);

	return len;
}

template<typename HB> bool VarLenCirBuf<HB>::Read(HB &header, void * data, size_t &len)
{
	std::unique_lock<std::mutex> umtxConsumer(this->consumer);
	if (this->hbuf.Empty() || this->cbuf.Empty())
		return true;

	this->hbuf.Read(&header, 1);
	if (len < this->GetDataLength(header)) {
		len = this->GetDataLength(header);
		return false;
	}
	len = this->GetDataLength(header);

	if (len > this->cbuf.GetDataSize())
		throw std::runtime_error("Fatal Error: VarLenCirBuf Corrupted!");

	if (data != nullptr)
		this->cbuf.Read((char*)data, len);

	return true;
}

template<typename HB> size_t VarLenCirBuf<HB>::Size()
{
	return this->hbuf.GetDataSize();
}

template<typename HB> bool VarLenCirBuf<HB>::Test(size_t hcnt, size_t dcnt)
{
	if ((hbuf.GetFreeSize() >= hcnt) && (cbuf.GetFreeSize() >= dcnt)) {
		return true;
	}

	return false;
}