#include "roseplayer/Metadata/MetadataReader.hpp"
#include "roseplayer/Core/Types.hpp"
#include <taglib/audioproperties.h>
#include <optional>
#include <taglib/tag.h>
#include <taglib/fileref.h>

namespace Rose::Metadata{

    namespace{
        
        std::optional<TagLib::FileRef> getRef(const std::filesystem::path &file){

            TagLib::FileRef fileRef{file.c_str(), true, TagLib::AudioProperties::Average};

            if(fileRef.isNull()) return std::nullopt;

            return {std::move(fileRef)};
        }

        void populateMetadata(ExtractedMetadata& metadata, const TagLib::Tag& tag){

            const std::string tagTitle = tag.title().to8Bit(true);

            if(!tagTitle.empty()) metadata.title = tagTitle;

            metadata.artist = tag.artist().to8Bit(true);
            metadata.album = tag.album().to8Bit(true);
            metadata.genre = tag.genre().to8Bit(true);
            metadata.trackNumber = tag.track();
        }

        void populateAudioProperties(ExtractedMetadata& metadata, const TagLib::AudioProperties& props){

            metadata.duration = std::chrono::milliseconds{props.lengthInMilliseconds()};
        }
    }    

    std::optional<ExtractedMetadata> getMetadata(const std::filesystem::path& file){

        auto ref = getRef(file);

        if(!ref) return std::nullopt;

        ExtractedMetadata metadata{};

        metadata.title = file.stem().string();

        if(const auto* tag = ref->tag()) populateMetadata(metadata, *tag);

        if(const auto* props = ref->audioProperties()) populateAudioProperties(metadata, *props);

        return metadata;
    }
}