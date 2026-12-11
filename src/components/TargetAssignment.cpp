#include "components/TargetAssignment.h"
#include "components/BossPhasesComponent.h"
#include "components/KeepDistanceFromTargetComponent.h"
#include "components/MoveTowardTargetComponent.h"
#include "components/ShootWhileStoppedComponent.h"
#include "components/SideAnimatorComponent.h"
#include "components/SpawnPeriodicallyComponent.h"
#include "components/Transform.h"
#include "core/Entity.h"

void zorynth::AssignTarget(Entity &entity, Handle<const Transform> target) {
  if (!target.IsValid()) {
    return;
  }
  const Handle<MoveTowardTargetComponent> mover =
      entity.GetComponent<MoveTowardTargetComponent>();
  if (mover.IsValid()) {
    mover.Get().SetTarget(target);
  }
  const Handle<KeepDistanceFromTargetComponent> keeper =
      entity.GetComponent<KeepDistanceFromTargetComponent>();
  if (keeper.IsValid()) {
    keeper.Get().SetTarget(target);
  }
  const Handle<ShootWhileStoppedComponent> shooter =
      entity.GetComponent<ShootWhileStoppedComponent>();
  if (shooter.IsValid()) {
    shooter.Get().SetTarget(target);
  }
  const Handle<BossPhasesComponent> phases =
      entity.GetComponent<BossPhasesComponent>();
  if (phases.IsValid()) {
    phases.Get().SetTarget(target);
  }
  const Handle<SpawnPeriodicallyComponent> spawner =
      entity.GetComponent<SpawnPeriodicallyComponent>();
  if (spawner.IsValid()) {
    spawner.Get().SetTarget(target);
  }
  const Handle<SideAnimatorComponent> animator =
      entity.GetComponent<SideAnimatorComponent>();
  if (animator.IsValid()) {
    animator.Get().SetTarget(target);
  }
}
