#pragma once
#include "native_vdp1_field_banks.h"

namespace lagi {
// Transactional native field roles. The renderer passes an explicit layout
// key and actual consumed frame-control bytes (not raw observed bytes).
// The caller separately decides which completed bank is composed for scanout.
class NativeVdp1RenderHistory {
public:
    struct Ticket {
        NativeVdp1History::Ticket color{};
        NativeVdp1FieldBankPlan roles{};
    };
    bool begin(std::uint64_t epoch,std::uint64_t publication,unsigned layout,
               std::uint8_t inhibitSwap,std::uint8_t retain,Ticket& out) {
        out={};
        if(!epoch || !publication || pending_)return false;
        if(epoch==epoch_ && layout==layout_ && publication<=last_)return false;
        if(epoch!=epoch_ || layout!=layout_ || (last_ && publication-last_!=1)) {
            reset();epoch_=epoch;layout_=layout;
        }
        const auto roles=planVdp1FieldBanks(draw_,inhibitSwap,retain);
        NativeVdp1History::Ticket color;
        if(!history_.begin(epoch,publication,roles.draw,!roles.clearPolygon,color))return false;
        // A missing retained surface is not an ordinary clear. Report an
        // unsupported transaction rather than silently erasing its history.
        if(!roles.clearPolygon && !color.preserve) {
            history_.finish(color,false);reset();return false;
        }
        pending_=color.serial;pendingPublication_=publication;pendingDraw_=roles.draw;
        out={color,roles};return true;
    }
    bool finish(const Ticket& ticket,bool accepted) {
        if(!pending_ || ticket.color.serial!=pending_ || ticket.color.bank!=pendingDraw_)
            return false;
        if(!history_.finish(ticket.color,accepted))return false;
        if(!accepted){reset();return true;}
        draw_=pendingDraw_;last_=pendingPublication_;pending_=pendingPublication_=0;
        return true;
    }
    void reset() {
        history_.reset();epoch_=last_=pending_=pendingPublication_=0;layout_=0;
        // Host history starts empty; choose bank 0 for its first normal draw.
        // These labels are not a claim about physical Saturn reset parity.
        draw_=1;pendingDraw_=0;
    }
private:
    NativeVdp1History history_{};
    std::uint64_t epoch_{},last_{},pending_{},pendingPublication_{};
    unsigned layout_{},draw_=1,pendingDraw_{};
};
} // namespace lagi
