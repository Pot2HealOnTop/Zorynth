#include "ui/UIElement.h"
#include "core/FieldVisitor.h"
#include "core/GameContext.h"
#include "ui/UIElementType.h"
#include <SFML/Graphics/RenderTarget.hpp>
#include <SFML/Graphics/View.hpp>
#include <optional>
#include <utility>

namespace {
REGISTER_UI_ELEMENT(UIElement);

bool IsInUnitRange(float value) { return value >= 0.f && value <= 1.f; }

sf::FloatRect ComputeScissor(const sf::RenderTarget &target,
                             const sf::RenderStates &states,
                             sf::FloatRect rect) {
  const sf::FloatRect transformed = states.transform.transformRect(rect);
  const sf::Vector2i topLeft = target.mapCoordsToPixel(transformed.position);
  const sf::Vector2i bottomRight =
      target.mapCoordsToPixel(transformed.position + transformed.size);
  const sf::Vector2f targetSize(target.getSize());
  const sf::FloatRect scissor(
      sf::Vector2f(topLeft).componentWiseDiv(targetSize),
      sf::Vector2f(bottomRight - topLeft).componentWiseDiv(targetSize));
  const std::optional<sf::FloatRect> clipped =
      scissor.findIntersection(target.getView().getScissor());
  return clipped.value_or(sf::FloatRect());
}

bool IsValidAnchor(sf::Vector2f anchor) {
  return IsInUnitRange(anchor.x) && IsInUnitRange(anchor.y);
}

float Larger(float left, float right) { return left > right ? left : right; }

float ComputeRequiredLength(float anchorSpan, float position, float size,
                            float minSize) {
  if (anchorSpan > 0.f) {
    return Larger(0.f, (minSize - size) / anchorSpan);
  }
  const float distance = position < 0.f ? -position : position;
  return distance + Larger(size, minSize);
}

float ConstrainLength(float length, float minLength, float maxLength) {
  if (maxLength > 0.f && length > maxLength) {
    length = maxLength;
  }
  return length < minLength ? minLength : length;
}

sf::Vector2f Scale(sf::Vector2f left, sf::Vector2f right) {
  return {left.x * right.x, left.y * right.y};
}
} // namespace

void zorynth::UIElement::Initialize(const GameContext &context) {
  if (m_isInitialized) {
    return;
  }
  m_isInitialized = true;
  if (m_localSources != nullptr) {
    const IDataSourceScope *parentScope =
        m_parent.IsValid() ? &m_parent.Get() : nullptr;
    m_localSources->ResolvePassedNames(context.DataSources, parentScope);
    m_localSources->CreateFiltered(context.DataSources, parentScope);
  }
  if (m_visibleValue.HasSource()) {
    m_visibleValue.Bind(context.DataSources, context.Assets, this);
  }
  OnInitialize(context);
  for (std::size_t index = 0; index < m_childCount; index++) {
    m_children[index]->Initialize(context);
  }
  BindCommands(m_initCommands, context, *this);
  BindCommands(m_updateCommands, context, *this);
  BindCommands(m_cleanUpCommands, context, *this);
  ExecuteCommands(m_initCommands);
}

bool zorynth::UIElement::IsVisibleInHierarchy() const {
  const UIElement *element = this;
  while (element != nullptr) {
    if (!element->IsVisible()) {
      return false;
    }
    const Handle<const UIElement> parent = element->GetParent();
    element = parent.IsValid() ? &parent.Get() : nullptr;
  }
  return true;
}

bool zorynth::UIElement::HasDescendantCapturingKeyboard() const {
  for (std::size_t index = 0; index < m_childCount; index++) {
    const UIElement &child = m_children[index].Get();
    if ((child.IsFocused() && child.IsCapturingKeyboard()) ||
        child.HasDescendantCapturingKeyboard()) {
      return true;
    }
  }
  return false;
}

void zorynth::UIElement::Update(const GameContext &context) {
  if (!m_isUpdateEnabled) {
    return;
  }
  FlushRemove(context);
  if (m_visibleValue.ConsumeChange()) {
    m_isVisible = m_visibleValue.GetValue();
  }
  OnUpdate(context);
  for (std::size_t index = 0; index < m_childCount; index++) {
    UIElement &child = m_children[index].Get();
    child.Initialize(context);
    child.Update(context);
  }
  ExecuteCommands(m_updateCommands);
}

void zorynth::UIElement::RenderOffscreen() {
  if (!m_isVisible) {
    return;
  }
  OnRenderOffscreen();
  for (std::size_t index = 0; index < m_childCount; index++) {
    m_children[index]->RenderOffscreen();
  }
}

void zorynth::UIElement::CleanUp(const GameContext &context) {
  if (!m_isInitialized) {
    return;
  }
  ExecuteCommands(m_cleanUpCommands);
  UnbindCommands(m_initCommands);
  UnbindCommands(m_updateCommands);
  UnbindCommands(m_cleanUpCommands);
  m_visibleValue.Unbind();
  for (std::size_t index = m_childCount; index > 0; index--) {
    m_children[index - 1]->CleanUp(context);
  }
  SetFocused(false);
  OnCleanUp(context);
  if (m_localSources != nullptr) {
    m_localSources->DestroyFiltered();
  }
  m_isInitialized = false;
}

zorynth::LocalDataSources &zorynth::UIElement::GetLocalSources() {
  if (m_localSources == nullptr) {
    m_localSources = std::make_unique<LocalDataSources>();
  }
  return *m_localSources;
}

void zorynth::UIElement::CheckPassedSource(std::string_view name) const {
  if (m_isInitialized) {
    Fatal("UIElement::PassSource: element '" + m_name +
          "' is already initialized, pass '" + std::string(name) + "' before");
  }
  if (m_localSources == nullptr || m_localSources->FindType(name) == nullptr) {
    Fatal("UIElement::PassSource: element '" + m_name +
          "' declares no source '" + std::string(name) + "'");
  }
}

void zorynth::UIElement::PassSource(std::string_view name,
                                    DataSourceBase &source) {
  CheckPassedSource(name);
  m_localSources->Pass(name, source);
}

void zorynth::UIElement::PassSource(std::string_view name,
                                    DataSourceAccess access) {
  CheckPassedSource(name);
  m_localSources->Pass(name, std::move(access));
}

void zorynth::UIElement::PassSourceByName(std::string_view name,
                                          std::string_view sourceName) {
  CheckPassedSource(name);
  m_localSources->PassByName(name, sourceName);
}

zorynth::DataSourceTypeId
zorynth::UIElement::FindLocalType(std::string_view name) const {
  if (m_localSources != nullptr) {
    const DataSourceTypeId type = m_localSources->FindType(name);
    if (type != nullptr) {
      return type;
    }
  }
  return m_parent.IsValid() ? m_parent.Get().FindLocalType(name) : nullptr;
}

zorynth::DataSourceBase *
zorynth::UIElement::FindLocalSource(std::string_view name) const {
  if (m_localSources != nullptr && m_localSources->FindType(name) != nullptr) {
    return m_localSources->FindSource(name);
  }
  return m_parent.IsValid() ? m_parent.Get().FindLocalSource(name) : nullptr;
}

bool zorynth::UIElement::IsLocalWritable(std::string_view name) const {
  if (m_localSources != nullptr && m_localSources->FindType(name) != nullptr) {
    return m_localSources->IsWritable(name);
  }
  return m_parent.IsValid() && m_parent.Get().IsLocalWritable(name);
}

void zorynth::UIElement::Describe(FieldVisitor &visitor) {
  if (!m_visibleValue.HasSource()) {
    m_visibleValue.SetValue(m_isVisible);
  }
  visitor.Field("visible", m_visibleValue);
  if (!m_visibleValue.HasSource()) {
    m_isVisible = m_visibleValue.GetValue();
    m_visibleValue.SetValue({});
  }
  visitor.Field("clip_children", m_isClippingChildren);
  sf::Vector2f anchorMin = m_anchorMin;
  sf::Vector2f anchorMax = m_anchorMax;
  visitor.Field("anchor_min", anchorMin);
  visitor.Field("anchor_max", anchorMax);
  SetAnchors(anchorMin, anchorMax);
  visitor.Field("pivot", m_pivot);
  visitor.Field("position", m_position);
  visitor.Field("size", m_size);
  sf::Vector2f minSize = m_minSize;
  sf::Vector2f maxSize = m_maxSize;
  visitor.Field("min_size", minSize);
  visitor.Field("max_size", maxSize);
  SetMinSize(minSize);
  SetMaxSize(maxSize);
  visitor.Field("fit_content", m_isFittingContent);
  float flex = m_flex;
  visitor.Field("flex", flex);
  SetFlex(flex);
  visitor.Field("focusable", m_isFocusable);
  visitor.Field("init", m_initCommands);
  visitor.Field("update", m_updateCommands);
  visitor.Field("cleanup", m_cleanUpCommands);
}

void zorynth::UIElement::BindCommands(
    const std::unique_ptr<UICommandList> &commands, const GameContext &context,
    UIElement &self) {
  if (commands != nullptr) {
    commands->Bind(context, self);
  }
}

void zorynth::UIElement::ExecuteCommands(
    const std::unique_ptr<UICommandList> &commands) {
  if (commands != nullptr && commands->IsBound()) {
    commands->Execute();
  }
}

void zorynth::UIElement::UnbindCommands(
    const std::unique_ptr<UICommandList> &commands) {
  if (commands != nullptr) {
    commands->Unbind();
  }
}

void zorynth::UIElement::SetAnchors(sf::Vector2f anchorMin,
                                    sf::Vector2f anchorMax) {
  if (!IsValidAnchor(anchorMin) || !IsValidAnchor(anchorMax)) {
    Fatal("UIElement::SetAnchors: anchors must be between 0 and 1");
  }
  if (anchorMin.x > anchorMax.x || anchorMin.y > anchorMax.y) {
    Fatal("UIElement::SetAnchors: anchor min must not exceed anchor max");
  }
  m_anchorMin = anchorMin;
  m_anchorMax = anchorMax;
}

void zorynth::UIElement::SetMinSize(sf::Vector2f minSize) {
  if (minSize.x < 0.f || minSize.y < 0.f) {
    Fatal("UIElement::SetMinSize: min size must not be negative");
  }
  m_minSize = minSize;
}

void zorynth::UIElement::SetMaxSize(sf::Vector2f maxSize) {
  if (maxSize.x < 0.f || maxSize.y < 0.f) {
    Fatal("UIElement::SetMaxSize: max size must not be negative");
  }
  m_maxSize = maxSize;
}

void zorynth::UIElement::SetFlex(float flex) {
  if (flex < 0.f) {
    Fatal("UIElement::SetFlex: flex must not be negative");
  }
  m_flex = flex;
}

void zorynth::UIElement::MeasureLayout() {
  for (std::size_t index = 0; index < m_childCount; index++) {
    UIElement &child = m_children[index].Get();
    if (child.m_isVisible) {
      child.MeasureLayout();
    }
  }
  m_measuredMinSize = ComputeMinSize();
}

sf::Vector2f zorynth::UIElement::ComputeMinSize() const {
  if (!m_isFittingContent) {
    return m_minSize;
  }
  const sf::Vector2f contentSize = ComputeContentSize();
  return {Larger(m_minSize.x, contentSize.x),
          Larger(m_minSize.y, contentSize.y)};
}

sf::Vector2f zorynth::UIElement::ComputeContentSize() const {
  sf::Vector2f contentSize;
  for (std::size_t index = 0; index < m_childCount; index++) {
    const UIElement &child = m_children[index].Get();
    if (!child.m_isVisible) {
      continue;
    }
    const sf::Vector2f anchorSpan = child.m_anchorMax - child.m_anchorMin;
    contentSize.x = Larger(
        contentSize.x,
        ComputeRequiredLength(anchorSpan.x, child.m_position.x, child.m_size.x,
                              child.m_measuredMinSize.x));
    contentSize.y = Larger(
        contentSize.y,
        ComputeRequiredLength(anchorSpan.y, child.m_position.y, child.m_size.y,
                              child.m_measuredMinSize.y));
  }
  return contentSize;
}

sf::Vector2f zorynth::UIElement::ApplySizeConstraints(sf::Vector2f size) const {
  return {ConstrainLength(size.x, m_measuredMinSize.x, m_maxSize.x),
          ConstrainLength(size.y, m_measuredMinSize.y, m_maxSize.y)};
}

void zorynth::UIElement::UpdateLayout(sf::FloatRect parentRect) {
  const sf::Vector2f anchorStart =
      parentRect.position + Scale(parentRect.size, m_anchorMin);
  const sf::Vector2f anchorSpan =
      Scale(parentRect.size, m_anchorMax - m_anchorMin);
  const sf::Vector2f size = ApplySizeConstraints(anchorSpan + m_size);
  const sf::Vector2f pivotPoint =
      anchorStart + Scale(anchorSpan, m_pivot) + m_position;
  m_rect = sf::FloatRect(pivotPoint - Scale(size, m_pivot), size);
  LayoutChildren();
}

void zorynth::UIElement::LayoutChildren() {
  for (std::size_t index = 0; index < m_childCount; index++) {
    m_children[index]->UpdateLayout(m_rect);
  }
}

void zorynth::UIElement::PlaceChild(std::size_t index, sf::FloatRect rect) {
  if (index >= m_childCount) {
    Fatal("UIElement::PlaceChild: index out of range");
  }
  UIElement &child = m_children[index].Get();
  child.m_rect = rect;
  child.LayoutChildren();
}

void zorynth::UIElement::RemoveChild(Handle<UIElement> child) {
  if (FindChildIndex(child) >= m_childCount) {
    Fatal("UIElement::RemoveChild: element is not a child");
  }
  if (IsPendingRemove(child)) {
    return;
  }
  m_pendingRemove[m_pendingRemoveCount] = child;
  m_pendingRemoveCount++;
}

void zorynth::UIElement::Destroy() {
  if (!m_parent.IsValid()) {
    Fatal("UIElement::Destroy: an element without parent cannot be "
          "destroyed");
  }
  m_parent.Get().RemoveChild(HandleOf<UIElement>(*this));
}

zorynth::Handle<zorynth::UIElement>
zorynth::UIElement::GetChild(std::size_t index) {
  if (index >= m_childCount) {
    Fatal("UIElement::GetChild: index out of range");
  }
  return m_children[index].GetHandle();
}

zorynth::Handle<const zorynth::UIElement>
zorynth::UIElement::GetChild(std::size_t index) const {
  if (index >= m_childCount) {
    Fatal("UIElement::GetChild: index out of range");
  }
  return m_children[index].GetHandle();
}

void zorynth::UIElement::SetFocused(bool isFocused) {
  if (m_isFocused == isFocused) {
    return;
  }
  m_isFocused = isFocused;
  if (isFocused) {
    OnFocusGained();
  } else {
    OnFocusLost();
  }
}

void zorynth::UIElement::draw(sf::RenderTarget &target,
                              sf::RenderStates states) const {
  if (!m_isVisible) {
    return;
  }
  DrawSelf(target, states);
  if (!m_isClippingChildren) {
    DrawChildren(target, states);
    DrawOverlay(target, states);
    return;
  }
  const sf::View previousView = target.getView();
  sf::View clippedView = previousView;
  clippedView.setScissor(ComputeScissor(target, states, m_rect));
  target.setView(clippedView);
  DrawChildren(target, states);
  target.setView(previousView);
  DrawOverlay(target, states);
}

void zorynth::UIElement::DrawClipped(sf::RenderTarget &target,
                                     sf::RenderStates states,
                                     sf::FloatRect clipRect,
                                     const sf::Drawable &drawable) {
  const sf::View previousView = target.getView();
  sf::View clippedView = previousView;
  clippedView.setScissor(ComputeScissor(target, states, clipRect));
  target.setView(clippedView);
  target.draw(drawable, states);
  target.setView(previousView);
}

void zorynth::UIElement::DrawChildren(sf::RenderTarget &target,
                                      sf::RenderStates states) const {
  for (std::size_t index = 0; index < m_childCount; index++) {
    target.draw(m_children[index].Get(), states);
  }
}

float zorynth::UIElement::MeasureContentWidth() const {
  float width = m_size.x;
  for (std::size_t index = 0; index < m_childCount; index++) {
    const UIElement &child = m_children[index].Get();
    if (!child.m_isVisible) {
      continue;
    }
    const float childWidth = child.m_position.x + child.MeasureContentWidth();
    if (childWidth > width) {
      width = childWidth;
    }
  }
  return width;
}

bool zorynth::UIElement::IsEditTime() const {
  if (m_isEditTime) {
    return true;
  }
  for (Handle<const UIElement> ancestor = m_parent; ancestor.IsValid();
       ancestor = ancestor.Get().GetParent()) {
    if (ancestor.Get().m_isEditTime) {
      return true;
    }
  }
  return false;
}

bool zorynth::UIElement::IsPointUnclipped(sf::Vector2f point) const {
  for (Handle<const UIElement> ancestor = m_parent; ancestor.IsValid();
       ancestor = ancestor.Get().GetParent()) {
    const UIElement &clipper = ancestor.Get();
    if (clipper.m_isClippingChildren && !clipper.m_rect.contains(point)) {
      return false;
    }
  }
  return true;
}

void zorynth::UIElement::FlushRemove(const GameContext &context) {
  for (std::size_t pending = 0; pending < m_pendingRemoveCount; pending++) {
    const std::size_t index = FindChildIndex(m_pendingRemove[pending]);
    m_pendingRemove[pending].Reset();
    m_children[index]->CleanUp(context);
    m_children[index].Reset();
    for (std::size_t next = index + 1; next < m_childCount; next++) {
      m_children[next - 1] = std::move(m_children[next]);
    }
    m_childCount--;
  }
  m_pendingRemoveCount = 0;
}

std::size_t
zorynth::UIElement::FindChildIndex(Handle<const UIElement> child) const {
  for (std::size_t index = 0; index < m_childCount; index++) {
    if (m_children[index].GetHandle() == child) {
      return index;
    }
  }
  return m_childCount;
}

zorynth::UIElement &zorynth::UIElement::FindAssetRoot() {
  UIElement *current = this;
  while (!current->m_isAssetRoot && current->m_parent.IsValid()) {
    current = &current->m_parent.Get();
  }
  return *current;
}

zorynth::Handle<zorynth::UIElement>
zorynth::UIElement::FindDescendant(std::string_view name) {
  for (std::size_t index = 0; index < m_childCount; index++) {
    UIElement &child = m_children[index].Get();
    if (child.m_name == name) {
      return m_children[index].GetHandle();
    }
    if (child.m_isAssetRoot) {
      continue;
    }
    const Handle<UIElement> found = child.FindDescendant(name);
    if (found.IsValid()) {
      return found;
    }
  }
  return {};
}

bool zorynth::UIElement::IsPendingRemove(Handle<const UIElement> child) const {
  for (std::size_t index = 0; index < m_pendingRemoveCount; index++) {
    if (m_pendingRemove[index] == child) {
      return true;
    }
  }
  return false;
}
