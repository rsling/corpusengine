<user-limit>
    <div if={opts.total > opts.wllimit}
            class="inline-block left">
        <div class="mb-3">
            <div if={opts.wllimit} class="align-left text-hint">
                {_( opts.wllimit > opts.screenLimit ? "wl.limit2" : "wl.limit", {
                        limit: window.Formatter.num(opts.wllimit),
                        screenlimit: window.Formatter.num(opts.screenLimit)
                    })}
                <a href={externalLink("wl_download_limits")} target="_blank">
                    {_("links.wl_download_limits")}
                </a>
            </div>
            <div if={!opts.wllimit && opts.total > opts.screenLimit}
                    class="align-left text-hint">
                {_("wl.limit3", [window.Formatter.num(opts.wllimit || opts.screenLimit)])}
                <button type="button" class="btn btn-flat btn-floating" onclick={onDownloadClick} aria-label={_("download")}>
                    <i class="material-icons notranslate blue-text" aria-hidden="true">file_download</i>
                </button>
            </div>
        </div>
    </div>

    <script>
        onDownloadClick(){
            window.scrollTo(0, 0)
            Dispatcher.trigger("FEATURE_TOOLBAR_SHOW_OPTIONS", "download")
        }
    </script>
</user-limit>
