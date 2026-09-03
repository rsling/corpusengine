<invalid-licence-bar class="invalid-licence-bar">
    <div ref="container" class="il-container center-align z-depth-1">
            <div class="il-content">
                <i class="il-icon material-icons">warning</i>
                <span class="il-message" ref="content">
                    <span class="hideOnMobile">{_("subscriptionNotValid")} - </span>{_("limitedAccess")}
                </span>
                <a href="{window.config.URL_RASPI}#pay/subscribe" class="btn btn-primary" target="_blank" rel="noopener">
                    {_("subscribe")}
                </a>
            </div>
    </div>
    <script>
        require("./invalid-licence-bar.scss")
    </script>
</invalid-licence-bar>