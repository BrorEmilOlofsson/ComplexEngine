#include "fmod.h"
#include "fmod_studio.h"
#include <unordered_map>
#include <array>
#include <cassert>
#include <iostream>
#include <utility>

#include "SoundEngineStructs.h"

struct SoundEngineImpl
{
private:

	struct Event
	{
		std::string Path;
		bool IsLoaded = false;
		FMOD_STUDIO_EVENTDESCRIPTION* FmodEventDesc = nullptr;
		int NextInstanceId = 0;
		int NextCallbackId = 0;
		std::unordered_map<unsigned int, FMOD_STUDIO_EVENTINSTANCE*> FmodEventInstances;
		std::unordered_map<unsigned int, std::shared_ptr<EventCallbackBase>> Callbacks;
	};

	typedef std::unordered_map<size_t, FMOD_CHANNEL*> ChannelMap;
	typedef std::unordered_map<std::string, FMOD_CHANNELGROUP*> ChannelGroupMap;
	typedef std::unordered_map<std::string, FMOD_SOUND*> SoundMap;
	typedef std::unordered_map<std::string, Event> EventMap;
	typedef std::unordered_map<std::string, FMOD_STUDIO_BANK*> BankMap;
	typedef std::unordered_map<std::string, FMOD_STUDIO_BUS*> BusMap;

	FMOD_CHANNELGROUP* myMasterChGrp;

	ChannelGroupMap myChannelGroups;
	ChannelMap myChannels;
	SoundMap mySounds;
	EventMap myEvents;
	BankMap myBanks;
	BusMap myBusses;

	std::string myRootDirectory;

	FMOD_STUDIO_SYSTEM* myFModStudioPtr = nullptr;
	FMOD_SYSTEM* myFModPtr = nullptr;

	size_t myNextChId = 1;

	bool isInitialized = false;

	FMOD_RESULT myLastError = FMOD_OK;

	inline static std::mutex myEventMutex{};

	static FMOD_RESULT F_CALLBACK ImplCallback(FMOD_STUDIO_EVENT_CALLBACK_TYPE aType, FMOD_STUDIO_EVENTINSTANCE* anEvent, void* /*someParams*/)
	{
		//myEventMutex.lock();

		// Convert to our own type.
		CALLBACKTYPE callbackType = (CALLBACKTYPE)aType;

		// Extract our event Id.
		void* valuePtr = nullptr;
		FMOD_Studio_EventInstance_GetUserData(anEvent, &valuePtr);
		// Some casting shenanigans.
		intptr_t ptr = reinterpret_cast<intptr_t>(valuePtr);
		const int eventId = static_cast<int>(ptr);
		FMOD_STUDIO_EVENTDESCRIPTION* eventDesc;
		FMOD_Studio_EventInstance_GetDescription(anEvent, &eventDesc);

		SoundEngineImpl* Impl = SoundEngine::GetImpl();

		char name[1024]{};
		int nameLength = 0;
		FMOD_Studio_EventDescription_GetPath(eventDesc, name, 1024, &nameLength);
		const std::string eventName(name);

		if (const auto event = Impl->myEvents.find(eventName); event != Impl->myEvents.end())
		{
			if (const auto callback = event->second.Callbacks.find(eventId); callback != event->second.Callbacks.end())
			{
				if (callback->second && callback->second->CallbackTypes & callbackType)
				{
					const SoundEventInstanceHandle handle(eventName, eventId);
					callback->second->Broadcast(callbackType, eventName, handle, callbackType);
				}
			}
		}

		//myEventMutex.unlock();

		return FMOD_OK;
	}

	bool GetAndEnsureLoaded(const std::string& anEventName, Event* outEvent)
	{
		assert(isInitialized && "SoundEngine::Init has not been called!");
		auto foundEvent = myEvents.find(anEventName);
		if (foundEvent == myEvents.end() || !foundEvent->second.IsLoaded)
		{
			LoadEvent(anEventName);
			foundEvent = myEvents.find(anEventName);
			if (foundEvent == myEvents.end() || !foundEvent->second.IsLoaded)
				return false;

			outEvent = &foundEvent->second;
			return true;
		}

		return false;
	}

public:

	bool Init(const std::string& aRootPath, unsigned int maxChannels = 64)
	{
		myRootDirectory = aRootPath;
		if (!myRootDirectory.empty() && myRootDirectory.back() != '\\')
		{
			myRootDirectory.append("\\");
		}

		FMOD_Studio_System_Create(&myFModStudioPtr, FMOD_VERSION);
		myLastError = FMOD_Studio_System_Initialize(myFModStudioPtr, static_cast<int>(maxChannels), FMOD_STUDIO_INIT_LIVEUPDATE, FMOD_INIT_PROFILE_ENABLE, nullptr);

		if (myLastError != FMOD_OK)
			return false;

		myLastError = FMOD_Studio_System_GetCoreSystem(myFModStudioPtr, &myFModPtr);
		if (myLastError != FMOD_OK)
			return false;

		myChannels.reserve(maxChannels);

		FMOD_System_GetMasterChannelGroup(myFModPtr, &myMasterChGrp);

		isInitialized = true;
		return true;
	}

	FMOD_RESULT GetLastError()
	{
		return myLastError;
	}

	unsigned GetEvents(std::vector<std::string>& outEventList)
	{
		unsigned int count = 0;
		for (auto It = myEvents.begin(); It != myEvents.end(); ++It)
		{
			outEventList.push_back(It->second.Path);
			count++;
		}

		return count;
	}

	SoundEngineImpl() = default;
	~SoundEngineImpl()
	{
		FMOD_Studio_System_UnloadAll(myFModStudioPtr);
		FMOD_Studio_System_Release(myFModStudioPtr);
	}

	bool IsPlaying(const size_t aChannelIndex)
	{
		FMOD_BOOL isActive = 0;
		FMOD_Channel_IsPlaying(myChannels.at(aChannelIndex), &isActive);
		return isActive;
	}

	void Update()
	{
		assert(isInitialized && "SoundEngine::Init has not been called!");
		std::vector<ChannelMap::iterator> stopped;
		for (ChannelMap::iterator It = myChannels.begin(); It != myChannels.end(); ++It)
		{
			FMOD_BOOL isActive = 0;
			FMOD_Channel_IsPlaying(It->second, &isActive);
			if (!isActive)
			{
				stopped.push_back(It);
			}
		}

		for (const auto& ch : stopped)
		{
			myChannels.erase(ch);
		}

		FMOD_Studio_System_Update(myFModStudioPtr);
	}

	bool LoadSoundFile(const std::string& aFileName, bool enable3d = false, bool shouldStream = false, bool shouldLoop = false)
	{
		assert(isInitialized && "SoundEngine::Init has not been called!");
		if (mySounds.find(aFileName) != mySounds.end())
		{
			// Already loaded
			return true;
		}

		// We always load looping to avoid click at the end of the file
		// if it's toggled later.
		FMOD_MODE loadMode = FMOD_DEFAULT | FMOD_LOOP_NORMAL;
		loadMode |= enable3d ? FMOD_3D : FMOD_2D;
		loadMode |= shouldStream ? FMOD_CREATESTREAM : FMOD_CREATECOMPRESSEDSAMPLE;

		FMOD_SOUND* ptr = nullptr;
		myLastError = FMOD_System_CreateSound(myFModPtr, (myRootDirectory + aFileName).c_str(), loadMode, nullptr, &ptr);
		if (ptr)
		{
			// Reset looping
			if (!shouldLoop)
			{
				myLastError = FMOD_Sound_SetMode(ptr, FMOD_LOOP_OFF);
			}

			mySounds[aFileName] = ptr;
			return true;
		}

		return false;
	}

	size_t PlaySound(const std::string& aFileName, const float aVolume = 1.0f)
	{
		return PlaySoundAtLocation(aFileName, aVolume);
	}

	bool RestartSound(size_t aChannelId)
	{
		if (aChannelId == 0)
			return false;

		if (const auto It = myChannels.find(aChannelId); It != myChannels.end())
		{
			FMOD_Channel_SetPosition(It->second, 0, FMOD_TIMEUNIT_MS);
			myLastError = FMOD_Channel_SetPaused(It->second, false);
			return myLastError == FMOD_OK;
		}

		return false;
	}

	bool StopSound(size_t aChannelId)
	{
		if (aChannelId == 0)
			return false;

		if (const auto It = myChannels.find(aChannelId); It != myChannels.end())
		{
			myLastError = FMOD_Channel_SetPaused(It->second, true);
			if (myLastError == FMOD_OK)
			{
				myChannels.erase(It);
				return true;
			}
		}

		return false;
	}

	size_t PlaySoundAtLocation(const std::string& aFileName, const float aVolume = 1.0f, std::array<float, 3> aPosition = { 0, 0, 0 })
	{
		assert(isInitialized && "SoundEngine::Init has not been called!");
		auto existingSound = mySounds.find(aFileName);
		if (existingSound == mySounds.end())
		{
			if (LoadSoundFile(aFileName, false, false))
			{
				existingSound = mySounds.find(aFileName);
			}
			else
			{
				return 0;
			}
		}

		FMOD_CHANNEL* soundChannel = nullptr;
		myLastError = FMOD_System_PlaySound(myFModPtr, existingSound->second, nullptr, true, &soundChannel);
		if (soundChannel)
		{
			FMOD_MODE currentMode;
			FMOD_Sound_GetMode(existingSound->second, &currentMode);
			if (currentMode & FMOD_3D)
			{
				FMOD_VECTOR relativePos;
				relativePos.x = aPosition[0];
				relativePos.y = aPosition[1];
				relativePos.z = aPosition[2];

				FMOD_Channel_Set3DAttributes(soundChannel, &relativePos, nullptr);
			}

			FMOD_Channel_SetVolume(soundChannel, aVolume);
			FMOD_Channel_SetPaused(soundChannel, false);

			const size_t chId = myNextChId++;
			myChannels[chId] = soundChannel;
			return chId;
		}

		return 0;
	}

	bool LoadBank(const std::string& aFileName, FMOD_STUDIO_LOAD_BANK_FLAGS someFlags)
	{
		assert(isInitialized && "SoundEngine::Init has not been called!");
		if (myBanks.find(aFileName) != myBanks.end())
			return true;  // Already loaded.

		FMOD_STUDIO_BANK* soundBank = nullptr;
		myLastError = FMOD_Studio_System_LoadBankFile(myFModStudioPtr, (myRootDirectory + aFileName).c_str(), someFlags, &soundBank);
		if (soundBank)
		{
			myBanks[aFileName] = soundBank;
			FMOD_STUDIO_EVENTDESCRIPTION* eventList[512]{};

			int eventCount = 0;
			FMOD_Studio_Bank_GetEventCount(soundBank, &eventCount);
			if (eventCount > 0)
			{
				FMOD_RESULT result = FMOD_Studio_Bank_GetEventList(soundBank, &*eventList, 512, &eventCount);
				for (auto ptr : eventList)
				{
					char path[512];
					int size = 0;
					result = FMOD_Studio_EventDescription_GetPath(ptr, path, 512, &size);
					std::string p(path);
					myEvents[path] = { path, false, nullptr };
				}
			}

			return true;
		}

		return false;
	}

	bool LoadBus(const std::string& aFileName, const std::string& anID)
	{
		assert(isInitialized && "SoundEngine::Init has not been called!");
		if (myBusses.find(aFileName) != myBusses.end())
			return true;  // Already loaded.
		FMOD_STUDIO_BUS* soundBus = nullptr;
		myLastError = FMOD_Studio_System_GetBus(myFModStudioPtr, (myRootDirectory + aFileName).c_str(), &soundBus);
		if (soundBus)
		{
			myBusses[anID] = soundBus;
			/*FMOD_STUDIO_EVENTDESCRIPTION* eventList[512]{};

			int eventCount = 0;
			FMOD_Studio_Bank_GetEventCount(soundBank, &eventCount);
			if (eventCount > 0)
			{
				FMOD_RESULT result = FMOD_Studio_Bank_GetEventList(soundBank, &*eventList, 512, &eventCount);
				for (auto ptr : eventList)
				{
					char path[512];
					int size = 0;
					result = FMOD_Studio_EventDescription_GetPath(ptr, path, 512, &size);
					std::string p(path);
					myEvents[path] = { path, false, nullptr };
				}
			}*/
			return true;
		}
		return false;
	}

	bool LoadEvent(const std::string& anEventName)
	{
		assert(isInitialized && "SoundEngine::Init has not been called!");
		//myEventMutex.lock();
		if (auto It = myEvents.find(anEventName); It != myEvents.end())
		{
			// We're aware of this event already.
			// Check if it's loaded.
			if (!It->second.IsLoaded)
			{
				FMOD_STUDIO_EVENTDESCRIPTION* eventDesc = nullptr;
				myLastError = FMOD_Studio_System_GetEvent(myFModStudioPtr, anEventName.c_str(), &eventDesc);
				if (eventDesc)
				{
					It->second.FmodEventDesc = eventDesc;
					It->second.IsLoaded = true;
					return true;
				}
			}
		}
		//myEventMutex.unlock();
		return false;
	}

	bool LoadEvent(const FMOD_GUID& anEventGUID)
	{
		assert(isInitialized && "SoundEngine::Init has not been called!");
		FMOD_STUDIO_EVENTDESCRIPTION* eventDesc = nullptr;
		FMOD_Studio_System_GetEventByID(myFModStudioPtr, &anEventGUID, &eventDesc);
		return false;
	}

	SoundEventInstanceHandle CreateEventInstance(const FMOD_GUID& anEventGUID)
	{
		assert(isInitialized && "SoundEngine::Init has not been called!");
		FMOD_STUDIO_EVENTDESCRIPTION* eventDesc = nullptr;
		myLastError = FMOD_Studio_System_GetEventByID(myFModStudioPtr, &anEventGUID, &eventDesc);

		if (myLastError == FMOD_OK)
		{
			char name[1024]{};
			int nameLength = 0;
			FMOD_Studio_EventDescription_GetPath(eventDesc, name, 1024, &nameLength);
			const std::string eventName(name);
			return CreateEventInstance(eventName);
		}

		return SoundEventInstanceHandle::InvalidHandle;
	}

	SoundEventInstanceHandle CreateEventInstance(const std::string& anEventName)
	{
		assert(isInitialized && "SoundEngine::Init has not been called!");
		auto foundEvent = myEvents.find(anEventName);
		if (foundEvent == myEvents.end() || !foundEvent->second.IsLoaded)
		{
			LoadEvent(anEventName);
			foundEvent = myEvents.find(anEventName);
			if (foundEvent == myEvents.end() || !foundEvent->second.IsLoaded)
				return SoundEventInstanceHandle::InvalidHandle;
		}

		Event& theEvent = foundEvent->second;

		FMOD_STUDIO_EVENTINSTANCE* eventInstance;
		myLastError = FMOD_Studio_EventDescription_CreateInstance(theEvent.FmodEventDesc, &eventInstance);
		if (eventInstance)
		{
			SoundEventInstanceHandle result(anEventName, theEvent.NextInstanceId++);
			theEvent.FmodEventInstances.insert({ result.GetId(),eventInstance });
			myLastError = FMOD_OK;
			return result;
		}

		return SoundEventInstanceHandle::InvalidHandle;
	}

	ChannelGroupHandle GetEventInstanceChannelGroup(const SoundEventInstanceHandle& anEventInstanceHandle)
	{
		if (anEventInstanceHandle.IsValid())
		{
			assert(isInitialized && "SoundEngine::Init has not been called!");
			const auto foundEvent = myEvents.find(anEventInstanceHandle.GetEvent());
			if (foundEvent != myEvents.end())
			{
				if (const auto foundInstance = foundEvent->second.FmodEventInstances.find(anEventInstanceHandle.GetId()); foundInstance != foundEvent->second.FmodEventInstances.end())
				{
					FMOD_CHANNELGROUP* temp;
					myLastError = FMOD_Studio_EventInstance_GetChannelGroup(foundInstance->second, &temp);
					std::string name;
					name.reserve(512);
					FMOD_ChannelGroup_GetName(temp, name.data(), static_cast<int>(name.capacity()));

					if (myLastError == FMOD_OK)
					{
						ChannelGroupHandle result(name);
						if (myChannelGroups.find(name) == myChannelGroups.end())
						{
							myChannelGroups.insert({ name, temp });
						}
						return result;
					}

					return ChannelGroupHandle::InvalidHandle;
				}
			}
		}

		myLastError = FMOD_ERR_EVENT_NOTFOUND;
		return ChannelGroupHandle::InvalidHandle;
	}

	bool PlayEvent(const SoundEventInstanceHandle& anEventInstanceHandle)
	{
		if (anEventInstanceHandle.IsValid())
		{
			assert(isInitialized && "SoundEngine::Init has not been called!");
			const auto foundEvent = myEvents.find(anEventInstanceHandle.GetEvent());
			if (foundEvent != myEvents.end())
			{
				if (const auto foundInstance = foundEvent->second.FmodEventInstances.find(anEventInstanceHandle.GetId()); foundInstance != foundEvent->second.FmodEventInstances.end())
				{
					myLastError = FMOD_Studio_EventInstance_Start(foundInstance->second);
					return myLastError == FMOD_OK;
				}
			}
		}

		myLastError = FMOD_ERR_EVENT_NOTFOUND;
		return false;
	}

	bool PlayEventAtLocation(const SoundEventInstanceHandle& anEventInstanceHandle, std::array<float, 3> aPosition = { 0, 0, 0 })
	{
		if (anEventInstanceHandle.IsValid())
		{
			assert(isInitialized && "SoundEngine::Init has not been called!");
			const auto foundEvent = myEvents.find(anEventInstanceHandle.GetEvent());
			if (foundEvent != myEvents.end())
			{
				if (const auto foundInstance = foundEvent->second.FmodEventInstances.find(anEventInstanceHandle.GetId()); foundInstance != foundEvent->second.FmodEventInstances.end())
				{
					/*FMOD_3D_ATTRIBUTES attributes;

					attributes.position = { aPosition[0], aPosition[1], aPosition[2] };
					attributes.velocity = { 0,0,0 };
					attributes.forward = { 0,0,0 };
					attributes.up = { 0,0,0 };

					myLastError = FMOD_Studio_EventInstance_Set3DAttributes(foundInstance->second, &attributes);*/
					if (SetEvent3DParameters(anEventInstanceHandle, aPosition))
					{
						std::cout << "Updated event with new 3D parameters" << std::endl;
					}
					myLastError = FMOD_Studio_EventInstance_Start(foundInstance->second);
					return myLastError == FMOD_OK;
				}
			}
		}

		myLastError = FMOD_ERR_EVENT_NOTFOUND;
		return false;
	}

	bool IsEventPlaying(const SoundEventInstanceHandle& anEventInstanceHandle)
	{
		FMOD_STUDIO_PLAYBACK_STATE state;
		if (anEventInstanceHandle.IsValid())
		{
			assert(isInitialized && "SoundEngine::Init has not been called!");
			const auto foundEvent = myEvents.find(anEventInstanceHandle.GetEvent());
			if (foundEvent != myEvents.end())
			{
				if (const auto foundInstance = foundEvent->second.FmodEventInstances.find(anEventInstanceHandle.GetId()); foundInstance != foundEvent->second.FmodEventInstances.end())
				{
					myLastError = FMOD_Studio_EventInstance_GetPlaybackState(foundInstance->second, &state);

					if (state == FMOD_STUDIO_PLAYBACK_STOPPED)
					{
						return false;
					}
					else
					{
						return true;
					}
				}
			}
		}

		myLastError = FMOD_ERR_EVENT_NOTFOUND;
		return false;
	}

	bool PlayEventOneShot(const std::string& anEventName)
	{
		assert(isInitialized && "SoundEngine::Init has not been called!");
		auto foundEvent = myEvents.find(anEventName);
		if (foundEvent == myEvents.end() || !foundEvent->second.IsLoaded)
		{
			LoadEvent(anEventName);
			foundEvent = myEvents.find(anEventName);
			if (foundEvent == myEvents.end() || !foundEvent->second.IsLoaded)
				return false;
		}

		FMOD_STUDIO_EVENTINSTANCE* eventInstance;
		myLastError = FMOD_Studio_EventDescription_CreateInstance(foundEvent->second.FmodEventDesc, &eventInstance);
		if (eventInstance)
		{
			myLastError = FMOD_Studio_EventInstance_Start(eventInstance);
			myLastError = FMOD_Studio_EventInstance_Release(eventInstance);
		}

		return myLastError == FMOD_OK;
	}

	bool PlayEventOneShot(const FMOD_GUID& anEventGUID)
	{
		assert(isInitialized && "SoundEngine::Init has not been called!");
		FMOD_STUDIO_EVENTDESCRIPTION* eventDesc = nullptr;
		myLastError = FMOD_Studio_System_GetEventByID(myFModStudioPtr, &anEventGUID, &eventDesc);

		if (myLastError == FMOD_OK)
		{
			char name[1024]{};
			int nameLength = 0;
			FMOD_Studio_EventDescription_GetPath(eventDesc, name, 1024, &nameLength);
			const std::string eventName(name);
			return PlayEventOneShot(eventName);
		}

		return myLastError == FMOD_OK;
	}

	bool RegisterCallback(const SoundEventInstanceHandle& aHandle, std::shared_ptr<EventCallbackBase> aPtr)
	{
		assert(isInitialized && "SoundEngine::Init has not been called!");
		if (!aHandle.IsValid())
			return false;

		const auto foundEvent = myEvents.find(aHandle.myEventName);
		if (foundEvent == myEvents.end())
		{
			return false;
		}

		Event& theEvent = foundEvent->second;

		if (const auto eventInstance = theEvent.FmodEventInstances.find(aHandle.GetId()); eventInstance != theEvent.FmodEventInstances.end())
		{
			if (const auto existingCallback = theEvent.Callbacks.find(aHandle.GetId()); existingCallback != theEvent.Callbacks.end())
			{
				theEvent.Callbacks.erase(existingCallback);
			}
			else
			{
				intptr_t val = (intptr_t)aHandle.GetId();
				FMOD_Studio_EventInstance_SetUserData(eventInstance->second, reinterpret_cast<void*>(val));
				myLastError = FMOD_Studio_EventInstance_SetCallback(eventInstance->second, ImplCallback, FMOD_STUDIO_EVENT_CALLBACK_ALL);
			}

			theEvent.Callbacks.insert({ aHandle.GetId(), aPtr });
			return true;
		}

		return false;
	}

	bool RemoveCallback(const SoundEventInstanceHandle& aHandle)
	{
		assert(isInitialized && "SoundEngine::Init has not been called!");
		if (!aHandle.IsValid())
			return false;

		const auto foundEvent = myEvents.find(aHandle.myEventName);
		if (foundEvent == myEvents.end())
		{
			return false;
		}

		Event& theEvent = foundEvent->second;
		if (const auto eventInstance = theEvent.FmodEventInstances.find(aHandle.GetId()); eventInstance != theEvent.FmodEventInstances.end())
		{
			if (const auto existingCallback = theEvent.Callbacks.find(aHandle.GetId()); existingCallback != theEvent.Callbacks.end())
			{
				theEvent.Callbacks.erase(existingCallback);
				FMOD_Studio_EventInstance_SetCallback(eventInstance->second, nullptr, FMOD_STUDIO_EVENT_CALLBACK_ALL);
				return true;
			}
		}

		return false;
	}

	bool SetEvent3DParameters(const SoundEventInstanceHandle& aHandle, std::array<float, 3> aPosition = { 0, 0, 0 }, std::array<float, 3> aVelocity = { 0, 0, 0 }, std::array<float, 3> aForwardVector = { 0, 0, 1 }, std::array<float, 3> aUpVector = { 0, 1, 0 })
	{
		assert(isInitialized && "SoundEngine::Init has not been called!");
		if (!aHandle.IsValid())
			return false;

		const auto foundEvent = myEvents.find(aHandle.myEventName);
		if (foundEvent == myEvents.end())
		{
			return false;
		}

		FMOD_VECTOR pos, vel, fwd, up;
		pos		=	{ aPosition[0], aPosition[1], aPosition[2] };
		vel		=	{ aVelocity[0], aVelocity[1], aVelocity[2] };
		fwd		=	{ aForwardVector[0], aForwardVector[1], aForwardVector[2] };
		up		=	{ aUpVector[0], aUpVector[1], aUpVector[2] };
		FMOD_3D_ATTRIBUTES attributes = { pos, vel, fwd, up };

		myLastError = FMOD_Studio_EventInstance_Set3DAttributes(foundEvent->second.FmodEventInstances[aHandle.GetId()], &attributes);
		return myLastError == FMOD_OK;
	}

	bool SetEventListenerMask(const SoundEventInstanceHandle& aHandle, unsigned int aMask)
	{
		assert(isInitialized && "SoundEngine::Init has not been called!");
		if (!aHandle.IsValid())
			return false;

		const auto foundEvent = myEvents.find(aHandle.myEventName);
		if (foundEvent == myEvents.end())
		{
			return false;
		}

		myLastError = FMOD_ERR_INVALID_HANDLE;

		if (const auto instance = foundEvent->second.FmodEventInstances.find(aHandle.GetId());
			instance != foundEvent->second.FmodEventInstances.end())
		{
			myLastError = FMOD_Studio_EventInstance_SetListenerMask(instance->second, aMask);
		}

		return myLastError == FMOD_OK;
	}

	bool SetEventPitch(const SoundEventInstanceHandle& aHandle, float aPitch)
	{
		assert(isInitialized && "SoundEngine::Init has not been called!");
		if (!aHandle.IsValid())
			return false;

		const auto foundEvent = myEvents.find(aHandle.myEventName);
		if (foundEvent == myEvents.end())
		{
			return false;
		}

		myLastError = FMOD_ERR_INVALID_HANDLE;

		if (const auto instance = foundEvent->second.FmodEventInstances.find(aHandle.GetId());
			instance != foundEvent->second.FmodEventInstances.end())
		{
			myLastError = FMOD_Studio_EventInstance_SetPitch(instance->second, aPitch);
		}

		return myLastError == FMOD_OK;
	}

	bool SetEventReverbLevel(const SoundEventInstanceHandle& aHandle, int anIndex, float aLevel)
	{
		assert(isInitialized && "SoundEngine::Init has not been called!");
		if (!aHandle.IsValid())
			return false;

		const auto foundEvent = myEvents.find(aHandle.myEventName);
		if (foundEvent == myEvents.end())
		{
			return false;
		}

		myLastError = FMOD_ERR_INVALID_HANDLE;

		if (const auto instance = foundEvent->second.FmodEventInstances.find(aHandle.GetId());
			instance != foundEvent->second.FmodEventInstances.end())
		{
			myLastError = FMOD_Studio_EventInstance_SetReverbLevel(instance->second, anIndex, aLevel);
		}

		return myLastError == FMOD_OK;
	}

	bool StopEvent(const SoundEventInstanceHandle& aHandle, bool immediately)
	{
		assert(isInitialized && "SoundEngine::Init has not been called!");
		if (!aHandle.IsValid())
			return false;

		const auto foundEvent = myEvents.find(aHandle.myEventName);
		if (foundEvent == myEvents.end())
		{
			return false;
		}

		myLastError = FMOD_ERR_INVALID_HANDLE;

		if (const auto instance = foundEvent->second.FmodEventInstances.find(aHandle.GetId());
			instance != foundEvent->second.FmodEventInstances.end())
		{
			const FMOD_STUDIO_STOP_MODE stopMode = immediately ? FMOD_STUDIO_STOP_IMMEDIATE : FMOD_STUDIO_STOP_ALLOWFADEOUT;
			myLastError = FMOD_Studio_EventInstance_Stop(instance->second, stopMode);
		}

		return myLastError == FMOD_OK;
	}

	bool GetEventParameter(const SoundEventInstanceHandle& aHandle, const std::string& aParameterName, float* outValue)
	{
		assert(isInitialized && "SoundEngine::Init has not been called!");
		if (!aHandle.IsValid())
			return false;

		const auto foundEvent = myEvents.find(aHandle.myEventName);
		if (foundEvent == myEvents.end())
		{
			return false;
		}

		myLastError = FMOD_ERR_INVALID_HANDLE;

		if (const auto instance = foundEvent->second.FmodEventInstances.find(aHandle.GetId());
			instance != foundEvent->second.FmodEventInstances.end())
		{
			myLastError = FMOD_Studio_EventInstance_GetParameterByName(instance->second, aParameterName.c_str(), outValue, nullptr);
		}

		return myLastError == FMOD_OK;
	}

	bool SetEventParameter(const SoundEventInstanceHandle& aHandle, const std::string& aParameterName, float value)
	{
		assert(isInitialized && "SoundEngine::Init has not been called!");
		if (!aHandle.IsValid())
			return false;

		const auto foundEvent = myEvents.find(aHandle.myEventName);
		if (foundEvent == myEvents.end())
		{
			return false;
		}

		myLastError = FMOD_ERR_INVALID_HANDLE;

		if (const auto instance = foundEvent->second.FmodEventInstances.find(aHandle.GetId());
			instance != foundEvent->second.FmodEventInstances.end())
		{
			myLastError = FMOD_Studio_EventInstance_SetParameterByName(instance->second, aParameterName.c_str(), value, false);
		}

		return myLastError == FMOD_OK;
	}

	bool SetGlobalParameter(const std::string& aParameterName, float aValue, bool ignoreSeekSpeed = false)
	{
		assert(isInitialized && "SoundEngine::Init has not been called!");
		myLastError = FMOD_Studio_System_SetParameterByName(myFModStudioPtr, aParameterName.c_str(), aValue, ignoreSeekSpeed);
		return myLastError == FMOD_OK;
	}

	bool GetGlobalParameter(const std::string& aParameterName, float* outValue)
	{
		assert(isInitialized && "SoundEngine::Init has not been called!");
		myLastError = FMOD_Studio_System_GetParameterByName(myFModStudioPtr, aParameterName.c_str(), outValue, nullptr);
		return myLastError == FMOD_OK;
	}

	bool SetVolume(unsigned int aChannel, float aVolumePct)
	{
		assert(isInitialized && "SoundEngine::Init has not been called!");
		if (auto ch = myChannels.find(aChannel); ch == myChannels.end())
		{
			myLastError = FMOD_ERR_INVALID_HANDLE;
		}
		else
		{
			myLastError = FMOD_Channel_SetVolume(ch->second, aVolumePct);
		}

		return myLastError == FMOD_OK;
	}

	bool SetVolume(const SoundEventInstanceHandle& aHandle, float aVolumePct)
	{
		assert(isInitialized && "SoundEngine::Init has not been called!");
		if (!aHandle.IsValid())
			return false;

		const auto foundEvent = myEvents.find(aHandle.myEventName);
		if (foundEvent == myEvents.end())
		{
			return false;
		}

		myLastError = FMOD_ERR_INVALID_HANDLE;

		if (const auto instance = foundEvent->second.FmodEventInstances.find(aHandle.GetId());
			instance != foundEvent->second.FmodEventInstances.end())
		{
			myLastError = FMOD_Studio_EventInstance_SetVolume(instance->second, aVolumePct);
		}

		return myLastError == FMOD_OK;
	}

	bool SetVolume(const ChannelGroupHandle& aGroupHandle, float aVolumePct)
	{
		assert(isInitialized && "SoundEngine::Init has not been called!");
		if (const auto ch = myChannelGroups.find(aGroupHandle.GetName()); ch == myChannelGroups.end())
		{
			myLastError = FMOD_ERR_INVALID_HANDLE;
		}
		else
		{
			if (ch->second)
			{
				myLastError = FMOD_ChannelGroup_SetVolume(ch->second, aVolumePct);
			}
			else
			{
				myChannelGroups.erase(ch);
				myLastError = FMOD_ERR_INVALID_HANDLE;
			}
		}

		return myLastError == FMOD_OK;
	}

	bool SetBusVolume(const std::string& anID, float aVolumePct)
	{
		assert(isInitialized && "SoundEngine::Init has not been called!");
		if (const auto bus = myBusses.find(anID); bus == myBusses.end())
		{
			return myLastError = FMOD_ERR_INVALID_STRING;
		}
		else
		{
			myLastError = FMOD_Studio_Bus_SetVolume(bus->second, aVolumePct);
		}
		return myLastError == FMOD_OK;
	}

	bool SetMasterVolume(float aVolumePct)
	{
		assert(isInitialized && "SoundEngine::Init has not been called!");
		if (!myMasterChGrp)
		{
			myLastError = FMOD_ERR_BADCOMMAND;
			return false;
		}

		myLastError = FMOD_ChannelGroup_SetVolume(myMasterChGrp, aVolumePct);

		return myLastError == FMOD_OK;
	}

	int GetNumListeners() const
	{
		assert(isInitialized && "SoundEngine::Init has not been called!");
		int numListeners;
		FMOD_System_Get3DNumListeners(myFModPtr, &numListeners);
		FMOD_Studio_System_GetNumListeners(myFModStudioPtr, &numListeners);
		return numListeners;
	}

	bool AddListener(const std::array<float, 3> aPosition = { 0, 0, 0 }, const std::array<float, 3> aVelocity = { 0, 0, 0 }, const std::array<float, 3> aForwardVector = { 0, 0, 1 }, const std::array<float, 3> aUpVector = { 0, 1, 0 })
	{
		std::cout << "Entered the addlistener" << std::endl;
		assert(isInitialized && "SoundEngine::Init has not been called!");
		std::cout << "Past assert" << std::endl;
		const int numListeners = GetNumListeners();
		if (numListeners < 8)
		{
			int num; 
			FMOD_Studio_System_GetNumListeners(myFModStudioPtr, &num);
				std::cout << "number of listeners before add: " << num << std::endl;
			
			FMOD_Studio_System_SetNumListeners(myFModStudioPtr, numListeners + 1);
			FMOD_Studio_System_GetNumListeners(myFModStudioPtr, &num);
			std::cout << "number of listeners after add: " << num << std::endl;
			//FMOD_VECTOR pos, vel, fwd, up;
			FMOD_3D_ATTRIBUTES attributes;

			attributes.position		=	{ aPosition[0], aPosition[1], aPosition[2] };
			attributes.velocity		=	{ aVelocity[0], aVelocity[1], aVelocity[2] };
			attributes.forward		=	{ aForwardVector[0], aForwardVector[1], aForwardVector[2] };
			attributes.up			=	{ aUpVector[0], aUpVector[1], aUpVector[2] };

			myLastError = FMOD_Studio_System_SetListenerAttributes(myFModStudioPtr, numListeners, &attributes, nullptr);
		}
		else
		{
			return myLastError = FMOD_ERR_TOOMANYCHANNELS;
		}
		EqualizeListenerWeights();
		return myLastError == FMOD_OK;
	}

	bool EqualizeListenerWeights()
	{
		const int numListeners = GetNumListeners();
		float quotientWeight = 1.0f / numListeners;
		for (size_t i = 0; i < numListeners; i++)
		{
			myLastError = FMOD_Studio_System_SetListenerWeight(myFModStudioPtr, static_cast<int>(i), quotientWeight);
		}
		return myLastError;
	}

	bool OverrideOtherListeners(int anIndex)
	{
		const int numListeners = GetNumListeners();
		if (numListeners > 0)
		{
			for (size_t i = 0; i < numListeners; i++)
			{
				if (i == anIndex)
				{
					myLastError = FMOD_Studio_System_SetListenerWeight(myFModStudioPtr, static_cast<int>(i), 1.0f);
				}
				else
				{
					myLastError = FMOD_Studio_System_SetListenerWeight(myFModStudioPtr, static_cast<int>(i), 0.0f);
				}
			}
			return myLastError;
		}
		else
		{
			myLastError = FMOD_ERR_BADCOMMAND;
		}

		return myLastError;
	}

	bool RemoveListener(int anIndex)
	{
		assert(isInitialized && "SoundEngine::Init has not been called!");
		const int numListeners = GetNumListeners();
		if (anIndex >= numListeners || numListeners == 1)
			return false;

		if (anIndex != numListeners)
		{
			// And here we go, move everything after this index forward.
			for (int i = anIndex; i < numListeners - 1; i++)
			{
				FMOD_3D_ATTRIBUTES attributes;
				/*FMOD_VECTOR pos, vel, fwd, up;
				FMOD_System_Get3DListenerAttributes(myFModPtr, i + 1, &pos, &vel, &fwd, &up);
				FMOD_System_Set3DListenerAttributes(myFModPtr, i, &pos, &vel, &fwd, &up);*/
				FMOD_Studio_System_GetListenerAttributes(myFModStudioPtr, i + 1, &attributes, nullptr);
				FMOD_Studio_System_SetListenerAttributes(myFModStudioPtr, i, &attributes, nullptr);
			}
		}
		myLastError = FMOD_Studio_System_SetNumListeners(myFModStudioPtr, numListeners - 1);
		//myLastError = FMOD_System_Set3DNumListeners(myFModPtr, numListeners - 1);

		return myLastError == FMOD_OK;
	}

	bool SetListenerTransform(int aListenerIndex, const std::array<float, 3> aPosition = { 0, 0, 0 }, const std::array<float, 3> aVelocity = { 0, 0, 0 }, const std::array<float, 3> aForwardVector = { 0, 0, 0 }, const std::array<float, 3> aUpVector = { 0, 0, 0 })
	{
		assert(isInitialized && "SoundEngine::Init has not been called!");
		if (aListenerIndex >= GetNumListeners())
		{
			return false;
		}

		FMOD_3D_ATTRIBUTES attributes;

		attributes.position		=	{ aPosition[0], aPosition[1], aPosition[2] };
		attributes.velocity		=	{ aVelocity[0], aVelocity[1], aVelocity[2] };
		attributes.forward		=	{ aForwardVector[0], aForwardVector[1], aForwardVector[2] };
		attributes.up			=	{ aUpVector[0], aUpVector[1], aUpVector[2] };
		std::cout << "Attributes pos " << attributes.position.x << std::endl;
		myLastError = FMOD_Studio_System_SetListenerAttributes(myFModStudioPtr, aListenerIndex, &attributes, nullptr);

		return myLastError == FMOD_OK;
	}


	bool GetListenerTransform(int aListenerIndex, std::array<float, 3>& aPosition, std::array<float, 3>& aVelocity, std::array<float, 3>& aForwardVector, std::array<float, 3>& aUpVector)
	{
		assert(isInitialized && "SoundEngine::Init has not been called!");
		FMOD_3D_ATTRIBUTES attributes;

		myLastError = FMOD_Studio_System_GetListenerAttributes(myFModStudioPtr, aListenerIndex, &attributes, nullptr);
		std::cout << "Get Listener Transform returns : " << myLastError << std::endl;
		if (myLastError == FMOD_OK)
		{
			aPosition		=	{ attributes.position.x, attributes.position.y, attributes.position.z };
			aVelocity		=	{ attributes.velocity.x, attributes.velocity.y, attributes.velocity.z };
			aForwardVector	=	{ attributes.forward.x, attributes.forward.y, attributes.forward.z };
			aUpVector		=	{ attributes.up.x, attributes.up.y, attributes.up.z };
			return true;
		}

		return false;
	}
};
