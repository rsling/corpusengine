<concordance-media-window class="concordance-media-window">
    <div if={show} class="mediaWindowWrapper z-depth-5">
        <div class="close right" onclick={onCloseClick} role="button" tabindex="0" onkeydown={SkE.activateOnKey} aria-label={_("close")}>
            <i class="material-icons notranslate grey-text material-clickable">close</i>
        </div>
        <div class="mediaWindowContent">
            <div class="center-align">
                <audio if={link.mediatype == "audio"} ref="audio" controls autoplay>
                    <source src={link.url}>
                    Your browser does not support playing audio files.
                </audio>
                <virtual if={link.mediatype == "video"}>
                    <iframe if={isYouTube()}
                            title={_("clickToOpenVideo")}
                            width="890"
                            height="501"
                            src="https://www.youtube-nocookie.com/embed/{getYouTubeVideoId()}?wmode=transparent&enablejsapi=1&rel=0&controls=1&autoplay=1"
                            frameborder="0"
                            allow="accelerometer; autoplay; clipboard-write; encrypted-media; gyroscope; picture-in-picture"
                            allowfullscreen>
                    </iframe>
                    <video if={!isYouTube()} ref="video" controls autoplay>
                        <source src={link.url}>
                        Your browser does not support playing video files.
                    </video>
                </virtual>
                <img if={link.mediatype == "image"} ref="image" src="{link.url}" loading="lazy" alt="">
            </div>
            <div class="fileInfo dividerTop grey-text">
                {_("file")}: {fileName}
                <br>
                <span>
                    URL: {link.url}
                </span>
                <a href={link.url} class="btn btn-floating btn-flat btn-small" target="_blank" role="button" aria-label={_("openInNewTab")}>
                    <i class="material-icons notranslate" aria-hidden="true">open_in_new</i>
                </a>
            </div>
        </div>
    </div>

    <script>
        require("./concordance-media-window.scss")

        this.show = false
        this.content = null

        onShow(link){
            let wasShown = this.show
            this.show = true
            this.link = link
            this.fileName = link.url.substring(link.url.lastIndexOf('/') + 1)
            if(this.fileName.indexOf("?") != -1){
                this.fileName = this.fileName.split("?")[0]
            }
            this.update()
            this.root.classList.add("show")
            if(wasShown && (link.mediatype == "audio" || link.mediatype == "video")){
                this.refs[link.mediatype].load()
                this.refs[link.mediatype].play()
            }
        }

        onCloseClick(evt){
            evt.preventUpdate = true
            this.close()
        }

        close(){
            if(this.show){
                this.show = false
                this.root.classList.remove("show")
                delay(this.update, 200)
            }
        }

        isYouTube(){
            return !!this.getYouTubeVideoId()
        }

        getYouTubeVideoId(){
            let match = this.link.url.match(/(?:https?:\/\/)?(?:www\.)?youtube\.com\/watch\?v=([^&]+)/)
            return match ? match[1] : null
        }

        this.on("mount", () => {
            Dispatcher.on("concordanceOpenMedia", this.onShow)
        })
        this.on("unmount", () => {
            Dispatcher.off("concordanceOpenMedia", this.onShow)
        })
    </script>
</concordance-media-window>
