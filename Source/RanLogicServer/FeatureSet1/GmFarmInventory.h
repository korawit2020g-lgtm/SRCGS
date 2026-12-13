#pragma once
// Only isolated, lease-backed Farm actors receive extra inventory capacity.
// This changes no premium state, player inventory setting, or global constant.
namespace gsaifarm {
inline bool EnableFullFarmInventory(GLChar* actor) {
    if(!actor || !actor->IsGsPersistentFarm())return false;
    const unsigned total=static_cast<unsigned>(EInvenTotalLine);
    const unsigned base=static_cast<unsigned>(GLCONST_CHAR::wInvenDefaultLine);
    if(base>total)return false;
    actor->m_cInventory.SetAddLine(static_cast<WORD>(total-base),true);
    return actor->m_cInventory.GetValidCellY(false)==total;
}
}
