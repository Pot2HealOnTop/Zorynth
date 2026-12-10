#ifndef __DAMAGE_STAT_COMPONENT
#define __DAMAGE_STAT_COMPONENT

#include "components/StatsWatcher.h"
#include "core/Component.h"
#include "core/Handle.h"

namespace zorynth {
class AttackComponent;
class ContactDamageComponent;
class Damage;
class DamageAuraComponent;
class StatsComponent;

class DamageStatComponent : public Component {
public:
  explicit DamageStatComponent(Handle<Entity> owner);

  void Initialize(const GameContext &context) override;
  void Update(const GameContext &context) override;
  void CleanUp(const GameContext &context) override;
  void Describe(FieldVisitor &visitor) override;

  void SetSlash(Handle<AttackComponent> slash);
  Handle<AttackComponent> GetSlash() { return m_slash; }
  Handle<const AttackComponent> GetSlash() const { return m_slash; }
  void SetContact(Handle<ContactDamageComponent> contact);
  Handle<ContactDamageComponent> GetContact() { return m_contact; }
  void SetAura(Handle<DamageAuraComponent> aura);
  Handle<DamageAuraComponent> GetAura() { return m_aura; }

private:
  Damage *FindSlashDamage();
  Damage *FindFinisherDamage();
  Damage *FindContactDamage();
  Damage *FindAuraDamage();
  static float ReadAmount(const Damage *damage);
  static void ApplyDamageStat(const StatsComponent &stats, Damage *damage,
                              float base);

  Handle<AttackComponent> m_slash;
  Handle<ContactDamageComponent> m_contact;
  Handle<DamageAuraComponent> m_aura;
  float m_base = 0.f;
  float m_finisherBase = 0.f;
  float m_contactBase = 0.f;
  float m_auraBase = 0.f;
  StatsWatcher m_watcher;
};
} // namespace zorynth

#endif // __DAMAGE_STAT_COMPONENT
