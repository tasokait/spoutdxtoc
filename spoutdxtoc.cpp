#include "spoutdxtoc.h"

#include <algorithm>
#include <string>
#include <vector>

/* Include SpoutDX and ignore its headers warnings */
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wunknown-pragmas"
#pragma GCC diagnostic ignored "-Wunused-function"
#pragma GCC diagnostic ignored "-Wunused-variable"

#include "SpoutDirectX.h"
#include "SpoutFrameCount.h"
#include "SpoutSenderNames.h"
#include "SpoutUtils.h"

#pragma GCC diagnostic pop

struct SpoutDXToCSenderNames {
    spoutSenderNames sendernames;
};

struct SpoutDXToCReceiver {
    std::string sendername;
    uint32_t lastShareHandle;
    uint32_t lastAdapterId;
    ID3D11Texture2D *sharedTexture;

    spoutSenderNames sendernames;
    spoutFrameCount frame;
    spoutDirectX dx;

    CRITICAL_SECTION cs;
    bool texture_locked;
    bool dx_open;
};
struct SpoutDXToCSender {
    uintptr_t pipewire;
    spoutDirectX dx;
    ID3D11Texture2D *sharedTexture;
    spoutFrameCount frame;
    CRITICAL_SECTION cs;
};

SPOUTDXTOC_SENDERNAMES *__stdcall SpoutDXToCNewSenderNames(void) {
    spoututils::EnableSpoutLogFile("C:\\spoutlog.txt");
    SPOUTDXTOC_SENDERNAMES *p = new SpoutDXToCSenderNames();
    return p;
}

void __stdcall SpoutDXToCFreeSenderNames(SPOUTDXTOC_SENDERNAMES *self) {
    assert(self != NULL);

    delete self;
}

int __stdcall SpoutDXToCGetSenderCount(SPOUTDXTOC_SENDERNAMES *self) {
    assert(self != NULL);

    return self->sendernames.GetSenderCount();
}

#define NAME_MAX_SIZE 256

bool __stdcall SpoutDXToCGetSender(SPOUTDXTOC_SENDERNAMES *self, int64_t index,
                                   char **sendername) {
    assert(self != NULL);
    assert(sendername != NULL && *sendername == NULL);

    *sendername = (char *)calloc(1, NAME_MAX_SIZE * sizeof(char));

    if (self->sendernames.GetSender((int)index, *sendername, NAME_MAX_SIZE))
        return true;

    free(*sendername);
    *sendername = NULL;

    return false;
}

static void vec_to_null_term_clist(std::vector<std::string> &vector,
                                   char ***list) {
    char **name;

    *list = (char **)calloc(vector.size() + 1, sizeof(char *));

    name = *list;
    for (std::string &s : vector) {
        *name = strdup(s.c_str());
        name++;
    }

    name = *list;
    assert(name[vector.size()] == NULL);
}

char **__stdcall SpoutDXToCGetSenderListSimple(SPOUTDXTOC_SENDERNAMES *self,
                                               uint32_t *ret_count) {
    assert(self != NULL);

    std::vector<std::string> senderlist;
    char **list = NULL;
    std::set<std::string> names;
    senderlist.assign(names.begin(), names.end());
    if (!self->sendernames.GetSenderNames(&names))
        return list;

    vec_to_null_term_clist(senderlist, &list);

    if (ret_count != NULL)
        *ret_count = senderlist.size();

    return list;
}

void __stdcall SpoutDXToCNamelistClear(SPOUTDXTOC_NAMELIST *namelist) {
    assert(namelist != NULL);

    if (namelist->list == NULL)
        return;

    for (uint32_t i = 0; namelist->list[i] != NULL; i++)
        free(namelist->list[i]);

    free(namelist->list);
    namelist->list = NULL;
}

void __stdcall SpoutDXToCFilterNames(SPOUTDXTOC_NAMELIST* current, SPOUTDXTOC_NAMELIST* filter_names, bool* filter){
    assert(current != NULL && filter_names != NULL && filter != NULL);
    uint32_t reverse_filter_count = 0;
    for(size_t i = 0; i < current->count; ++i){
        bool drop = false;
        for(size_t j = 0; j < filter_names->count; ++j){
            if((drop = (filter[j] && !std::strcmp(filter_names->list[j], current->list[i])))){
                free(current->list[i]);
                break;
            }
        }
        if(!drop)
            current->list[reverse_filter_count++] = current->list[i];
    }
    //the size never changed so don't process further and just return
    if(current->count == reverse_filter_count)
        return;
    current->count = reverse_filter_count;
    //all of list got removed, so just free the whole list and return it
    if(!reverse_filter_count){
        free(current->list);
        current->list = NULL;
        return;
    }
    char **tmp = (char**)realloc(current->list, reverse_filter_count * sizeof(char *));
    if(tmp)
        current->list = tmp;
}

bool __stdcall SpoutDXToCGetSenderList(SPOUTDXTOC_SENDERNAMES *self,
                                       SPOUTDXTOC_NAMELIST *old_list,
                                       SPOUTDXTOC_NAMELIST *ret_senders,
                                       SPOUTDXTOC_NAMELIST *ret_added,
                                       SPOUTDXTOC_NAMELIST *ret_removed) {
    assert(self != NULL);

    if (ret_senders == NULL) {
        assert(ret_added != NULL && ret_added->list == NULL);
        assert(ret_removed != NULL && ret_removed->list == NULL);
    } else {
        assert(ret_senders->list == NULL);
        assert(ret_added == NULL || ret_added->list == NULL);
        assert(ret_removed == NULL || ret_removed->list == NULL);
    }

    std::vector<std::string> senderlist, list, removed;
    std::set<std::string> names;

    if (!self->sendernames.GetSenderNames(&names))
        return false;
    list.assign(names.begin(), names.end());
    senderlist = list;

    for (size_t i = 0; i < old_list->count; i++) {
        std::string sender(old_list->list[i]);
        auto it = std::find(list.begin(), list.end(), sender);

        if (it != list.end())
            list.erase(it);
        else
            removed.push_back(sender);
    }

    if (list.empty() && removed.empty())
        return false;

    if (ret_senders != NULL) {
        vec_to_null_term_clist(senderlist, &ret_senders->list);
        ret_senders->count = senderlist.size();
    }

    if (ret_added != NULL) {
        vec_to_null_term_clist(list, &ret_added->list);
        ret_added->count = list.size();
    }

    if (ret_removed != NULL) {
        vec_to_null_term_clist(removed, &ret_removed->list);
        ret_removed->count = removed.size();
    }

    return true;
}

SPOUTDXTOC_RECEIVER *__stdcall SpoutDXToCNewReceiver(const char *SenderName) {
    SPOUTDXTOC_RECEIVER *p = new SpoutDXToCReceiver();

    InitializeCriticalSection(&p->cs);

    p->sendername = std::string(SenderName);
    p->frame.CreateAccessMutex(SenderName);
    p->frame.EnableFrameCount(SenderName);
    return p;
}
SPOUTDXTOC_RECEIVER *__stdcall SpoutDXToCAddReceiver(SPOUTDXTOC_RECEIVER *self ,const char *SenderName) {
    assert(self != NULL);
    SPOUTDXTOC_RECEIVER *p = new SpoutDXToCReceiver();

    InitializeCriticalSection(&p->cs);

    p->sendername = std::string(SenderName);
    p->frame.CreateAccessMutex(SenderName);
    p->frame.EnableFrameCount(SenderName);
    p->dx.OpenDirectX11(self->dx.GetDX11Device());
    p->dx_open = true;
    return p;
}
void __stdcall SpoutDXToCFreeReceiver(SPOUTDXTOC_RECEIVER *self) {
    assert(self != NULL);

    self->frame.CleanupFrameCount();
    self->frame.CloseAccessMutex();

    if (self->sharedTexture) {
        self->sharedTexture->Release();
        self->sharedTexture = nullptr;
    }

    if (self->dx_open)
        self->dx.CloseDirectX11();

    DeleteCriticalSection(&self->cs);

    delete self;
}

int __stdcall SpoutDXToCFreeSender(SPOUTDXTOC_SENDER *alt_self, SPOUTDXTOC_SENDERNAMES* sendernames, const char* name) {
    assert(alt_self != NULL);

    if (alt_self->sharedTexture) {
        alt_self->sharedTexture->Release();
        alt_self->sharedTexture = nullptr;
    }

    //alt_self->dx.;
    sendernames->sendernames.ReleaseSenderName(name);
    alt_self->dx.CloseDirectX11();

    alt_self->frame.CleanupFrameCount();
    alt_self->frame.CloseAccessMutex();

    DeleteCriticalSection(&alt_self->cs);

    delete alt_self;
    return 0;
}

bool __stdcall SpoutDXToCIsConnected(SPOUTDXTOC_RECEIVER *self) {
    assert(self != NULL);

    SharedTextureInfo info;
    if (!self->sendernames.getSharedInfo(self->sendername.c_str(), &info) || info.width == 0 || info.height == 0 || info.shareHandle == 0)
        return false;

    return true;
}

static bool InitDXTexture(SPOUTDXTOC_RECEIVER *self, uintptr_t shareHandle) {
    IDXGIAdapter *pAdapter = nullptr;

    SpoutLogNotice("InitDXTexture %x", shareHandle);

    if (self->sharedTexture) {
        self->sharedTexture->Release();
        self->sharedTexture = nullptr;
    }

    if (!shareHandle)
        return false;

    if (self->dx_open) {
        //sanity check
        if(!self->dx.GetDX11Device())
            return false;
        SpoutLogNotice(
            "Importing texture 0x%lx into existing DX adapter (index=%d)",
            shareHandle, self->lastAdapterId);
        // Try to open the share handle with the same device
        if (self->dx.OpenDX11shareHandle(self->dx.GetDX11Device(),
                                         &self->sharedTexture,
                                         (HANDLE)shareHandle))
            return true;

        SpoutLogNotice("Import failed");
        return false;
    }

    // First time
    SpoutLogNotice("Importing texture 0x%lx, trying all adapters", shareHandle);

    const int nAdapters = self->dx.GetNumAdapters();
    for (int i = 0; i < nAdapters; i++) {
        SpoutLogNotice("Trying adapter %d", i);
        if (!self->dx.SetAdapter(i))
            continue;

        // Set the adapter pointer for CreateDX11device to use temporarily
        self->dx.SetAdapterPointer(pAdapter);
        if (!self->dx.OpenDirectX11(nullptr))
            continue;

        // Try to open the share handle with the device created from the adapter
        if (self->dx.OpenDX11shareHandle(self->dx.GetDX11Device(),
                                         &self->sharedTexture,
                                         (HANDLE)shareHandle)) {
            self->lastAdapterId = i;
            self->dx_open = true;
            SpoutLogNotice("Texture import succeeded");
            return true;
        }

        self->dx.CloseDirectX11();
    }

    SpoutLogError("All adapters failed to import the texture");

    return false;
}

void __stdcall SpoutDXToCHoldingOnReceiver(SPOUTDXTOC_RECEIVER *self ,double fps){
    self->frame.HoldFps(fps);
}
void __stdcall SpoutDXToCHoldingOnSender(SPOUTDXTOC_SENDER *alt_self ,double fps){
    alt_self->frame.HoldFps(fps);
}
bool __stdcall SpoutDXToCGetSenderInfo(SPOUTDXTOC_RECEIVER *self, SPOUTDXTOC_SENDERINFO *info, int *changexpect) {
    assert(self != NULL);
    assert(info != NULL);

    SharedTextureInfo sinfo;
    if (!self->sendernames.getSharedInfo(self->sendername.c_str(), &sinfo) || sinfo.width == 0 || sinfo.height == 0 || sinfo.shareHandle == 0)
        return false;
    if(!self->frame.IsFrameCountEnabled())
        self->frame.EnableFrameCount(self->sendername.c_str());
    if(self->dx_open){
        if(!self->sharedTexture)
            return false;
        D3D11_TEXTURE2D_DESC desc;
        EnterCriticalSection(&self->cs);
        self->sharedTexture->GetDesc(&desc);
        LeaveCriticalSection(&self->cs);
        //sanity check
        if(desc.Width != sinfo.width || desc.Height != sinfo.height || desc.Format != sinfo.format)
            return false;
    }
    info->shareHandle = sinfo.shareHandle;
    info->width = sinfo.width;
    info->height = sinfo.height;
    info->format = sinfo.format;
    info->usage = sinfo.usage;
    info->changed = false;

    if (!(*changexpect) && (self->lastShareHandle != sinfo.shareHandle)) {
        // Just free the existing texture, defer creating the new one to
        // SpoutDXToCUpdateDXTexture() to work around a race
        EnterCriticalSection(&self->cs);
        self->texture_locked = false;
        bool success = InitDXTexture(self, info->shareHandle);
        LeaveCriticalSection(&self->cs);
        self->frame.GetNewFrame();
        if(self->frame.GetSenderFrame() > 0 && !info->fps){
            //spout really does not report if the sender is holding onto a specific fps, so we test for 2 second, if fps of both seconds are equal, the sender is holding on that fps
            double fps;
            time_t start = time(NULL);
            while(difftime(time(NULL), start) < 1.0){
                self->frame.GetNewFrame();
                self->frame.GetSenderFrame();
                fps = self->frame.GetSenderFps();
            }
            double f_fps = fps;
            start = time(NULL);
            while(difftime(time(NULL), start) < 1.0){
                self->frame.GetNewFrame();
                self->frame.GetSenderFrame();
                fps = self->frame.GetSenderFps();
            }
            info->fps = (f_fps == fps) ? fps : -1;
        }else if(!info->fps)
            info->fps = -1;
        if(success){
            self->lastShareHandle = 0;
            info->changed = true;
        }
        return success;
    }else if (*changexpect) {
        self->lastShareHandle = sinfo.shareHandle;
        (*changexpect)--;
    }
    return true;
}

bool SpoutDXToCUpdateDXTexture(SPOUTDXTOC_RECEIVER *self,
                               SPOUTDXTOC_SENDERINFO *info) {

    EnterCriticalSection(&self->cs);

    self->lastShareHandle = 0;
    self->texture_locked = false;
    bool success = InitDXTexture(self, info->shareHandle);

    LeaveCriticalSection(&self->cs);

    if (!success)
        return false;

    self->lastShareHandle = info->shareHandle;
    info->adapterId = self->lastAdapterId;

    return true;
}

bool __stdcall SpoutDXToCCheckTextureAccess(SPOUTDXTOC_RECEIVER *self) {
    assert(self != NULL);
    bool ret = true;

    EnterCriticalSection(&self->cs);

    if (self->sharedTexture) {
        self->texture_locked = ret =
            self->frame.CheckTextureAccess(self->sharedTexture);
    }

    LeaveCriticalSection(&self->cs);
    return ret;
}

bool __stdcall SpoutDXToCAllowTextureAccess(SPOUTDXTOC_RECEIVER *self) {
    assert(self != NULL);
    bool ret = true;

    EnterCriticalSection(&self->cs);

    if (self->sharedTexture && self->texture_locked)
        ret = self->frame.AllowTextureAccess(self->sharedTexture);

    LeaveCriticalSection(&self->cs);
    return ret;
}

bool __stdcall SpoutDXToCGetFrameCount(SPOUTDXTOC_RECEIVER *self,
                                       uint64_t *framecount) {
    assert(self != NULL);

    bool ret = self->frame.GetNewFrame();

    if (framecount)
        *framecount = self->frame.GetSenderFrame();

    return ret;
}

SPOUTDXTOC_SENDER* __stdcall SpoutDXToCAddSender(const char* name, unsigned int width, unsigned int height, DXGI_FORMAT format,SPOUTDXTOC_SENDERNAMES* sendernames, uintptr_t* handle){
    SpoutDXToCSender *p = new SpoutDXToCSender();
    InitializeCriticalSection(&p->cs);

    IDXGIAdapter *pAdapter = nullptr;
    const int nAdapters = p->dx.GetNumAdapters();
    for (int i = 0; i < nAdapters; i++) {
        SpoutLogNotice("Trying adapter %d", i);
        if (!p->dx.SetAdapter(i))
            continue;

        // Set the adapter pointer for CreateDX11device to use temporarily
        p->dx.SetAdapterPointer(pAdapter);
        if (!p->dx.OpenDirectX11(nullptr)){
            continue;
        }else{
            break;
        }
    }
    ID3D11Texture2D* pSharedTex = nullptr;
    HANDLE share;
    p->dx.CreateSharedDX11Texture(p->dx.GetDX11Device(), width, height, format, &pSharedTex, share);
    p->pipewire = (uintptr_t)share;
    p->sharedTexture = pSharedTex;
    *handle = p->pipewire;
    sendernames->sendernames.CreateSender(const_cast<char*>(name), width, height, (HANDLE)p->pipewire, (DWORD)format);
    p->frame.EnableFrameCount(name);
    return p;
}

int __stdcall SpoutDXToCGetMetaData(SPOUTDXTOC_RECEIVER *self, D3D11_TEXTURE2D_DESC1 *metadata){
    assert(self != NULL);
    EnterCriticalSection(&self->cs);
    if(!self->sharedTexture){
        LeaveCriticalSection(&self->cs);
        return 1;
    }
    ID3D11Texture2D1 *sharedTexture1;
    self->sharedTexture->QueryInterface(__uuidof(ID3D11Texture2D1), (void**)&sharedTexture1);
    sharedTexture1->GetDesc1(metadata);
    sharedTexture1->Release();
    LeaveCriticalSection(&self->cs);
    return 0;
}

LUID __stdcall SpoutDXToCGetLUIDReciever(SPOUTDXTOC_RECEIVER *self){
    assert(self != NULL);
    IDXGIDevice* dxgiDevice;
    ID3D11Device* device = self->dx.GetDX11Device();
    LUID lu;
    if(device)
        return lu;
    EnterCriticalSection(&self->cs);
    self->dx.GetDX11Device()->QueryInterface(IID_PPV_ARGS(&dxgiDevice));

    IDXGIAdapter* adapter;
    dxgiDevice->GetAdapter(&adapter);
    DXGI_ADAPTER_DESC desc = {};
    adapter->GetDesc(&desc);
    lu = desc.AdapterLuid;
    dxgiDevice->Release();
    adapter->Release();
    LeaveCriticalSection(&self->cs);
    return lu;
}

LUID __stdcall SpoutDXToCGetLUIDSender(SPOUTDXTOC_SENDER *alt_self){
    assert(alt_self != NULL);
    IDXGIDevice* dxgiDevice;
    ID3D11Device* device = alt_self->dx.GetDX11Device();
    LUID lu;
    if(device)
        return lu;
    EnterCriticalSection(&alt_self->cs);
    alt_self->dx.GetDX11Device()->QueryInterface(IID_PPV_ARGS(&dxgiDevice));

    IDXGIAdapter* adapter;
    dxgiDevice->GetAdapter(&adapter);
    DXGI_ADAPTER_DESC desc = {};
    adapter->GetDesc(&desc);
    lu = desc.AdapterLuid;
    dxgiDevice->Release();
    adapter->Release();
    LeaveCriticalSection(&alt_self->cs);
    return lu;
}
bool __stdcall SpoutDXToCGetReceiverTexture(SPOUTDXTOC_RECEIVER *self, LONG_PTR **hSharedTexture) {
    assert(self != NULL);
    bool ret = true;

    EnterCriticalSection(&self->cs);

    if (self->sharedTexture) {
        SpoutLogError("we should have a shared texture");
        *hSharedTexture = (LONG_PTR *)self->sharedTexture;
    } else {
        ret = false;
    }

    LeaveCriticalSection(&self->cs);
    return ret;
}
bool __stdcall SpoutDXToCGetSenderTexture(SPOUTDXTOC_SENDER *self, LONG_PTR **hSharedTexture) {
    assert(self != NULL);
    bool ret = true;

    EnterCriticalSection(&self->cs);

    if (self->sharedTexture) {
        SpoutLogError("we should have a shared texture");
        *hSharedTexture = (LONG_PTR *)self->sharedTexture;
    } else {
        ret = false;
    }

    LeaveCriticalSection(&self->cs);
    return ret;
}
bool __stdcall SpoutDXToCGetReceiverDXDevice(SPOUTDXTOC_RECEIVER *self, ID3D11Device **hDX11Device) {
    assert(self != NULL);

    if(self->dx_open){
        *hDX11Device = self->dx.GetDX11Device();
        return true;
    }

    return false;
}
bool __stdcall SpoutDXToCGetSenderDXDevice(SPOUTDXTOC_SENDER *self, ID3D11Device **hDX11Device) {
    assert(self != NULL);

    *hDX11Device = self->dx.GetDX11Device();

    if(!*hDX11Device)
        return false;

    return true;
}
