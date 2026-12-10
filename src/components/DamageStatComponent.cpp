#include "components/DamageStatComponent.h"
#include "abilities/Damage.h"
#include "components/AttackComponent.h"
#include "components/ContactDamageComponent.h"
#include "components/DamageAuraComponent.h"
#include "components/StatsComponent.h"
#include "core/ComponentType.h"
#include "core/Fatal.h"
#include "core/FieldVisitor.h"

REGISTER_COMPONENT(DamageStatComponent);

zorynth::DamageStatComponent::DamageStatComponent(Handle<Entity> owner)
    : Component(owner) {}

void zorynth::DamageStatComponent::Initialize(const GameContext &) {
  if (FindSlashDamage() == nullptr && FindContactDamage() == nullptr &&
      FindAuraDamage() == nullptr) {
    Fatal("DamageStatComponent::Initialize: no damage to drive");
  }
  m_base = ReadAmount(FindSlashDamage());
  m_finisherBase = ReadAmount(FindFinisherDamage());
  m_contactBase = ReadAmount(FindContactDamage());
  m_auraBase = ReadAmount(FindAuraDamage());
  m_watcher.Reset();
}

void zorynth::DamageStatComponent::Update(const GameContext &) {
  const StatsComponent *stats = m_watcher.FindChange(GetOwner().Get());
  if (stats == nullptr) {
    return;
  }
  ApplyDamageStat(*stats, FindSlashDamage(), m_base);
  ApplyDamageStat(*stats, FindFinisherDamage(), m_finisherBase);
  ApplyDamageStat(*stats, FindContactDamage(), m_contactBase);
  ApplyDamageStat(*stats, FindAuraDamage(), m_auraBase);
}

void zorynth::DamageStatComponent::CleanUp(const GameContext &) {
  m_watcher.Reset();
}

void zorynth::DamageStatComponent::Describe(FieldVisitor &visitor) {
  Handle<AttackComponent> slash = m_slash;
  visitor.Field("slash", slash);
  SetSlash(slash);
  Handle<ContactDamageComponent> contact = m_contact;
  visitor.Field("contact", contact);
  SetContact(contact);
  Handle<DamageAuraComponent> aura = m_aura;
  visitor.Field("aura", aura);
  SetAura(aura);
}

void zorynth::DamageStatComponent::SetSlash(Handle<AttackComponent> slash) {
  if (slash.IsValid() && slash.Get().GetOwner() != GetOwner()) {
    Fatal("DamageStatComponent::SetSlash: slash owned by another entity");
  }
  m_slash = slash;
}

void zorynth::DamageStatComponent::SetContact(
    Handle<ContactDamageComponent> contact) {
  if (contact.IsValid() && contact.Get().GetOwner() != GetOwner()) {
    Fatal("DamageStatComponent::SetContact: contact owned by another entity");
  }
  m_contact = contact;
}

void zorynth::DamageStatComponent::SetAura(Handle<DamageAuraComponent> aura) {
  if (aura.IsValid() && aura.Get().GetOwner() != GetOwner()) {
    Fatal("DamageStatComponent::SetAura: aura owned by another entity");
  }
  m_aura = aura;
}

zorynth::Damage *zorynth::DamageStatComponent::FindSlashDamage() {
  return m_slash.IsValid() ? m_slash.Get().GetDamage() : nullptr;
}

zorynth::Damage *zorynth::DamageStatComponent::FindFinisherDamage() {
  return m_slash.IsValid() ? m_slash.Get().GetFinisherDamage() : nullptr;
}

zorynth::Damage *zorynth::DamageStatComponent::FindContactDamage() {
  return m_contact.IsValid() ? m_contact.Get().GetDamage() : nullptr;
}

zorynth::Damage *zorynth::DamageStatComponent::FindAuraDamage() {
  return m_aura.IsValid() ? m_aura.Get().GetDamage() : nullptr;
}

float zorynth::DamageStatComponent::ReadAmount(const Damage *damage) {
  return damage != nullptr ? damage->GetAmount() : 0.f;
}

void zorynth::DamageStatComponent::ApplyDamageStat(const StatsComponent &stats,
                                                   Damage *damage, float base) {
  if (damage != nullptr) {
    damage->SetAmount(stats.Apply(Stat::Damage, base));
  }
}
