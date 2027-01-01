#pragma once

#include <d3d11.h>
#include <d3d11_3.h>
#include <stdbool.h>
#include <stdint.h>
#include <vulkan/vulkan.h>

#ifdef __cplusplus
extern "C" {
    #endif

    typedef struct SpoutDXToCSenderNames SPOUTDXTOC_SENDERNAMES;
    typedef struct SpoutDXToCReceiver SPOUTDXTOC_RECEIVER;
    typedef struct SpoutDXToCSender SPOUTDXTOC_SENDER;

    typedef struct {
        char **list;
        uint32_t count;
    } SPOUTDXTOC_NAMELIST;

    typedef struct {
        uint8_t changed;
        uintptr_t shareHandle;
        uint32_t width;
        uint32_t height;
        uint32_t format;
        double fps;
        uint32_t usage;
        uint32_t adapterId;
    } SPOUTDXTOC_SENDERINFO;

    /* Returns NULL if Wine stub in use */
    SPOUTDXTOC_SENDERNAMES *SpoutDXToCNewSenderNames(void);

    void SpoutDXToCFreeSenderNames(SPOUTDXTOC_SENDERNAMES *self);

    int SpoutDXToCGetSenderCount(SPOUTDXTOC_SENDERNAMES *self);

    bool SpoutDXToCGetSender(SPOUTDXTOC_SENDERNAMES *self, int64_t index,
                             char **sendername);

    /* Returns a NULL-terminated list */
    char **SpoutDXToCGetSenderListSimple(SPOUTDXTOC_SENDERNAMES *self,
                                         uint32_t *ret_count);

    void SpoutDXToCNamelistClear(SPOUTDXTOC_NAMELIST *namelist);

    /* TODO: Document it */
    bool SpoutDXToCGetSenderList(SPOUTDXTOC_SENDERNAMES *self,
                                 SPOUTDXTOC_NAMELIST *old_list,
                                 SPOUTDXTOC_NAMELIST *ret_senders,
                                 SPOUTDXTOC_NAMELIST *ret_added,
                                 SPOUTDXTOC_NAMELIST *ret_removed);
    void SpoutDXToCFilterNames(SPOUTDXTOC_NAMELIST* current, SPOUTDXTOC_NAMELIST* filter_names, bool* filter);

    SPOUTDXTOC_RECEIVER *SpoutDXToCNewReceiver(const char *SenderName);
    SPOUTDXTOC_RECEIVER *SpoutDXToCAddReceiver(SPOUTDXTOC_RECEIVER *self ,const char *SenderName);
    void SpoutDXToCFreeReceiver(SPOUTDXTOC_RECEIVER *self);
    bool SpoutDXToCIsConnected(SPOUTDXTOC_RECEIVER *self);
    void SpoutDXToCHoldingOnReceiver(SPOUTDXTOC_RECEIVER *self ,double fps);
    void SpoutDXToCHoldingOnSender(SPOUTDXTOC_SENDER *alt_self ,double fps);
    bool SpoutDXToCGetSenderInfo(SPOUTDXTOC_RECEIVER *self, SPOUTDXTOC_SENDERINFO *info, int *changexpect);
    bool SpoutDXToCUpdateDXTexture(SPOUTDXTOC_RECEIVER *self,
                                   SPOUTDXTOC_SENDERINFO *info);
    bool SpoutDXToCCheckTextureAccess(SPOUTDXTOC_RECEIVER *self);
    bool SpoutDXToCAllowTextureAccess(SPOUTDXTOC_RECEIVER *self);
    bool SpoutDXToCGetFrameCount(SPOUTDXTOC_RECEIVER *self, uint64_t *framecount);
    bool SpoutDXToCGetReceiverTexture(SPOUTDXTOC_RECEIVER *self, LONG_PTR **hSharedTexture);
    bool SpoutDXToCGetSenderTexture(SPOUTDXTOC_SENDER *alt_self, LONG_PTR **hSharedTexture);
    bool SpoutDXToCGetReceiverDXDevice(SPOUTDXTOC_RECEIVER *self, ID3D11Device **hDX11Device);
    bool SpoutDXToCGetSenderDXDevice(SPOUTDXTOC_SENDER *self, ID3D11Device **hDX11Device);

    LUID SpoutDXToCGetLUIDReciever(SPOUTDXTOC_RECEIVER *self);
    LUID SpoutDXToCGetLUIDSender(SPOUTDXTOC_SENDER *alt_self);
    int SpoutDXToCGetMetaData(SPOUTDXTOC_RECEIVER *self, D3D11_TEXTURE2D_DESC1* metadata);

    SPOUTDXTOC_SENDER* SpoutDXToCAddSender(const char* name, unsigned int width, unsigned int height, DXGI_FORMAT format,SPOUTDXTOC_SENDERNAMES* sendernames, uintptr_t* handle);
    int SpoutDXToCFreeSender(SPOUTDXTOC_SENDER *alt_self, SPOUTDXTOC_SENDERNAMES* sendernames, const char* name);

    #ifdef __cplusplus
}
#endif
