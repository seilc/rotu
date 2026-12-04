#ifndef ZLIGHTWEIGHT_H
#define ZLIGHTWEIGHT_H

#include "containers.h"
#include "xMemMgr.h"

class zLightweightSystemBase
{
public:
    virtual void SceneSetup() {}
    virtual void Reset() {}
    virtual void Update(F32) {}
    virtual void Render() {}
    virtual void PostRender2d() const {}
    virtual void PostRender3d() const {}
    virtual void Exit() {}
};

#define MAX_LIGHTWEIGHT_SYSTEMS 10

class zLightweightManager
{
public:
    static void Setup();
    static void Exit();
    static void Reset();
    static void Update(F32 dt);
    static void Render();
    static void PostRender2d();
    static void PostRender3d();
    static void SceneSetup();
    static void RegisterLightweight(zLightweightSystemBase* newSystem);

    static S32 systemCount;
    static zLightweightSystemBase* system[MAX_LIGHTWEIGHT_SYSTEMS];
};

template <class T, S32 size>
class zLightweightSystem : public zLightweightSystemBase
{
    T object[size];
    zLightweightSystem** system;
    U32 current_id;

public:
    zLightweightSystem(zLightweightSystem** system) : system(system)
    {
        current_id = size;
        zLightweightManager::RegisterLightweight(this);
        T::Setup();
    }

    void Exit()
    {
        for (S32 i = 0; i < size; i++) {
            if (object[i].IsUsed()) {
                object[i].Reset();
            }
            object[i].Destroy();
            object[i].SetUsed(false);
        }
        T::Exit();
        *system = NULL;
    }

    void Reset()
    {
        for (S32 i = 0; i < size; i++) {
            object[i].Reset();
            object[i].SetUsed(false);
        }
    }

    U32 Add(const T& new_object)
    {
        for (S32 i = 0; i < size; i++) {
            if (!object[i].IsUsed()) {
                object[i] = new_object;

                U32 id = current_id + i;
                object[i].id = id;

                U32 old_id = current_id;
                current_id += size;
                if (current_id < old_id) {
                    current_id = size;
                }
                return id;
            }
        }
        return 0;
    }

    T* Get(U32 handle)
    {
        U32 i = handle % size;
        if (object[i].IsHandle(handle)) {
            return &object[i];
        }
        return NULL;
    }

    T* GetIndex(U32 index)
    {
        return &object[index];
    }

    void Update(F32 dt)
    {
        T::StaticUpdate(dt);
        for (S32 i = 0; i < size; i++) {
            if (object[i].IsUsed()) {
                object[i].Update(dt);
            }
        }
    }

    void Render()
    {
        T::RenderStart();
        for (S32 i = 0; i < size; i++) {
            if (object[i].IsUsed()) {
                object[i].Render();
            }
        }
        T::RenderEnd();
    }

    void PostRender2d() const
    {
        T::PostRenderStart();
        for (S32 i = 0; i < size; i++) {
            if (object[i].IsUsed()) {
                object[i].PostRender2d();
            }
        }
        T::PostRenderEnd();
    }

    void PostRender3d() const
    {
        T::PostRenderStart();
        for (S32 i = 0; i < size; i++) {
            if (object[i].IsUsed()) {
                object[i].PostRender3d();
            }
        }
        T::PostRenderEnd();
    }

    void SceneSetup()
    {
        T::SceneSetup();
    }
};

template <class T, S32 size>
class zLightweight
{
    friend class zLightweightSystem<T, size>;

    bool used;
    U32 id;

public:
    static zLightweightSystem<T, size>*& GetSystem()
    {
        static zLightweightSystem<T, size>* system = NULL;
        if (system == NULL) {
            system = new (eMemStaticType_0, eMemMgrTag_Lightweight) zLightweightSystem<T, size>(&system);
        }
        return system;
    }

    zLightweight(bool used) : used(used) {}

    virtual void Render() const {}
    virtual void PostRender2d() const {}
    virtual void PostRender3d() const {}
    virtual void Update(F32) {}
    virtual void Destroy() {}
    virtual void Reset() {}

    static void StaticUpdate(F32) {}
    static void RenderStart() {}
    static void RenderEnd() {}
    static void PostRenderStart() {}
    static void PostRenderEnd() {}
    static void SceneSetup() {}
    static void Exit() { GetSystem() = NULL; }

    static U32 Add(const T& new_object)
    {
        return GetSystem()->Add(new_object);
    }

    static T* Get(U32 handle)
    {
        return GetSystem()->Get(handle);
    }

    static T* GetIndex(U32 index)
    {
        return GetSystem()->GetIndex(index);
    }

    bool IsUsed() const { return used; }

    bool IsHandle(U32 handle) const
    {
        return used && handle == id;
    }

    void SetUsed(bool value)
    {
        used = value;
    }
};

template <class T>
class zLightweightList : public zLightweightSystemBase
{
protected:
    typedef typename pool_list<T>::node_type node_type;

public:
    void Init(S32 size)
    {
        zLightweightManager::RegisterLightweight(this);
        list.create(size, eMemMgrTag_Lightweight, NULL);
    }

    void Reset()
    {
        node_type* itr = list.begin();
        node_type* end = list.end();
        while (itr != end) {
            if (itr->value.IsActive()) {
                itr->value.Reset();
            }
            itr = itr->next;
        }
        list.clear();
    }

    void SceneSetup()
    {
        T::SceneSetup();
        node_type* currentNode = list.get_buffer();
        node_type* const endNode = currentNode + list.max_size();
        while (currentNode != endNode) {
            currentNode->value.Setup();
            currentNode++;
        }
    }

    void Update(F32 dt)
    {
        node_type* itr = list.begin();
        node_type* end = list.end();
        while (itr != end) {
            if (itr->value.IsActive()) {
                itr->value.Update(dt);
                itr = itr->next;
            } else {
                node_type* next = itr->next;
                list.erase(itr);
                itr = next;
            }
        }
    }

    void Render()
    {
        node_type* itr = list.begin();
        node_type* end = list.end();
        while (itr != end) {
            if (itr->value.IsActive()) {
                itr->value.Render();
            }
            itr = itr->next;
        }
    }

    void PostRender2d() const
    {
        node_type* itr = list.begin();
        node_type* end = list.end();
        while (itr != end) {
            if (itr->value.IsActive()) {
                itr->value.PostRender2d();
            }
            itr = itr->next;
        }
    }

    void PostRender3d() const
    {
        node_type* itr = list.begin();
        node_type* end = list.end();
        while (itr != end) {
            if (itr->value.IsActive()) {
                itr->value.PostRender3d();
            }
            itr = itr->next;
        }
    }

    void Exit()
    {
        node_type* currentNode = list.get_buffer();
        node_type* const endNode = currentNode + list.max_size();
        while (currentNode != endNode) {
            currentNode->value.Exit();
            currentNode++;
        }
    }

    T* GetFree()
    {
        if (list.size() >= list.max_size()) {
            return NULL;
        }
        list.push_front();
        return &list.front();
    }

    S32 FreeCount()
    {
        return list.max_size() - list.size();
    }

    bool IsFull()
    {
        return list.size() >= list.max_size();
    }

protected:
    pool_list<T> list;
};

#endif
