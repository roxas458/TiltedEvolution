#include <Messages/RequestActionEvents.h>
#include <TiltedCore/Serialization.hpp>
#include <limits>

void RequestActionEvents::SerializeRaw(TiltedPhoques::Buffer::Writer& aWriter) const noexcept
{
    Serialization::WriteVarInt(aWriter, Actions.size());

    for (const auto& [serverId, batch] : Actions)
    {
        Serialization::WriteVarInt(aWriter, serverId);
        Serialization::WriteVarInt(aWriter, batch.OwnershipEpoch);
        Serialization::WriteVarInt(aWriter, batch.Actions.size());

        for (const auto& action : batch.Actions)
            action.GenerateDifferential(ActionEvent{}, aWriter);
    }
}

void RequestActionEvents::DeserializeRaw(TiltedPhoques::Buffer::Reader& aReader) noexcept
{
    ClientMessage::DeserializeRaw(aReader);

    const auto count = Serialization::ReadVarInt(aReader);

    for (auto i = 0u; i < count; ++i)
    {
        const uint32_t cServerId = Serialization::ReadVarInt(aReader) & 0xFFFFFFFF;
        auto& batch = Actions[cServerId];
        const auto cEpoch = Serialization::ReadVarInt(aReader);
        batch.OwnershipEpoch = cEpoch <= std::numeric_limits<uint32_t>::max() ? static_cast<uint32_t>(cEpoch) : 0;

        batch.Actions.resize(Serialization::ReadVarInt(aReader));

        for (auto& action : batch.Actions)
            action.ApplyDifferential(aReader);
    }
}
