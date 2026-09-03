<frequency-links-column class="quickLinkColumn">
    <label>{_(opts.column.labelId)}</label>
    <div each={link in opts.column.links} class="btn doubleLinks quickLink {disabled: link.disabled}">
        <a href={link.href}
                id="btn_{link.id}"
                class="button_reset link currentTabLink tooltipped"
                data-tooltip={link.tooltip}
                role="button">
            {_(link.labelId)}
        </a>
        <a href={link.href} target="_blank" class="button_reset newTabLink tooltipped" data-tooltip={_("openInNewTab")} role="button">
            <i class="material-icons notranslate" aria-hidden="true">open_in_new</i>
            <span class="visually-hidden">{_("openInNewTab")}</span>
        </a>
    </div>

    <script>
        require("./frequency-links-column.scss")
        this.mixin("tooltip-mixin")
    </script>
</frequency-links-column>
